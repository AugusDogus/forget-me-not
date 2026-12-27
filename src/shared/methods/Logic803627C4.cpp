#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/RoomGroup.h"
#include "game/RoomObjects.h"
#include "game/Task.h"
#include "game/WorldLighting.h"

RoomObject::RoomObject()
    : tree3(0), tree4(0), tree5(0), geometry(0), taskF4(0), taskF8(0), taskFC(0), enabled(true) {
    roomEnv = new ("RoomObject.cpp", 280) RoomLighting;
    gTasks->Register(roomEnv, 0x3002);
    mapEnv = new ("RoomObject.cpp", 283) MapLighting;
    gTasks->Register(mapEnv, 0x3002);
}

RoomObject::~RoomObject() {
    ReleaseRoomResources(this);
    delete mapEnv;
    delete roomEnv;
    delete geometry;
}

RoomLighting::~RoomLighting() {}

extern "C" {
extern const RoomArchive lbl_1_data_4794[];
extern void* gSaveGame;
extern void* gResidentManager;
extern void* gSoundManager;

s32 ResolveRoomVariant(s32 room);
void SetRoomChangeTree(DoorList*, void*);
u32 CreateMapDoorActors(DoorList*, RoomEntry**);
void ClearRoomChangeTree(DoorList*);
AnimationBank* UnpackAnimationBank(void*);
void LoadMapWater(RoomGeometry*, void*, GplResource*);
void LoadAlternateCharacterModel(s32, s32);
void LoadMotionSlot(s32, s32);
void AcquireResidentModelSlot(void*, s32, s32);
void LoadChapterCharacterModel(s32);
void LoadBaseResidentSlot(void*, s32);
s32 PushSoundArchiveGroup(void*, s32, s32);
}

static inline void LoadRoomActor(s32 actor, s32 slot) {
    LoadAlternateCharacterModel(actor, slot);
    LoadMotionSlot(lbl_1_rodata_1C70[slot], 0);
    AcquireResidentModelSlot(gResidentManager, actor, slot);
}

static inline void SelectSpouseVariant(s32& variant, s32 spouse, s32 first) {
    if (spouse == 2) {
        variant = first + 2;
        return;
    }
    s32 room = first + 1;
    if (spouse == 3) {
        room = first;
    }
    variant = room;
}

void RoomObject::Load(s32 room) {
    TaskManager* tasks = gTasks;
    archive.Load(lbl_1_data_4794[ResolveRoomVariant(room)].path);
    tree3 = static_cast<ObjectTreeData*>(archive.At(3));
    tree3->Relocate();
    tree4 = static_cast<ObjectTreeData*>(archive.At(4));
    tree4->Relocate();
    tree5 = static_cast<ObjectTreeData*>(archive.At(5));
    tree5->Relocate();

    // Archive entry 7 stores map change points.
    RoomEntry* points[32];
    DoorList loader;
    SetRoomChangeTree(&loader, archive.At(7));
    u32 count = CreateMapDoorActors(&loader, points);
    for (u32 i = 0; i < count; ++i) {
        changes.Append(points[i]);
        tasks->Register(points[i], 0xD000);
    }
    ClearRoomChangeTree(&loader);

    GeoPalette* palette = LoadGeoPalette(static_cast<GeoPalette*>(archive.At(1)));
    TexturePalette* textures = static_cast<TexturePalette*>(archive.At(2))->Unpack();
    CreateGplHandle(&resource);
    resource->Init(palette);
    resource->Bind(textures);
    instances = new ("RoomObject.cpp", 372) GplInstance*[resource->Count()];
    for (u16 i = 0; i < resource->Count(); ++i) {
        CreateDisplayObject(&instances[i], resource, i, 0);
    }

    // Skeletons and animation banks occur in pairs from entry 13 onward.
    Mtx identity;
    PSMTXIdentity(identity);
    models = new ("RoomObject.cpp", 381) ActorModel*[archive.handle.entryNum - 13];
    animations = new ("RoomObject.cpp", 382) RoomAnimation[archive.handle.entryNum - 13];
    for (u32 entry = 13, i = 0; entry < archive.handle.entryNum; entry += 2, ++i) {
        animations[i].skeleton = UnpackSkeleton(archive.At(entry));
        CreateModel(&models[i], animations[i].skeleton, resource, 0);
        animations[i].animation = UnpackAnimationBank(archive.At(entry + 1));
        models[i]->Pose()->SetMatrix(identity);
        models[i]->SetAnimation(animations[i].animation, 0, 0, 0.0f);
    }

    geometry = new ("RoomObject.cpp", 394) RoomGeometry;
    LoadMapWater(geometry, archive.At(6), GetRoomGplResource(this));
    MapWorld* world = MapWorld::Instance();
    world->LoadAll();
    world->Load(archive.At(8), 0);
    world->Load(archive.At(9), 1);
    world->SetGround(0);
    roomEnv->Load(static_cast<LightTable*>(archive.At(10)),
                  static_cast<LightTable*>(archive.At(12)),
                  static_cast<AmbientData*>(archive.At(11)));
    mapEnv->Load("mapenv.llt", "mapenv.lam", "mapenv.lfg");
    PlaceRoomObjects(this, ResolveRoomVariant(room));

    s32 variant = ResolveRoomVariant(room);
    s32 spouse = Field<s32>(gSaveGame, 0x27E54);
    switch (variant) {
    case 45:
        SelectSpouseVariant(variant, spouse, 53);
        break;
    case 46:
        SelectSpouseVariant(variant, spouse, 56);
        break;
    case 5:
        SelectSpouseVariant(variant, spouse, 68);
        break;
    case 49:
        SelectSpouseVariant(variant, spouse, 71);
        break;
    case 6:
        SelectSpouseVariant(variant, spouse, 74);
        break;
    }

    switch (variant) {
    case 31:
        if (gClock->Chapter() >= 2) {
            LoadRoomActor(9, 7);
        }
        break;
    case 17:
        LoadRoomActor(20, 8);
        break;
    case 18:
        LoadRoomActor(27, 11);
        break;
    case 27:
        LoadRoomActor(8, 6);
        break;
    case 38:
        LoadRoomActor(31, 12);
        break;
    case 53:
        LoadRoomActor(1, 14);
        // fall through
    case 56:
        LoadRoomActor(3, 0);
        break;
    case 54:
        LoadRoomActor(1, 15);
        // fall through
    case 57:
        LoadRoomActor(4, 2);
        break;
    case 55:
        LoadRoomActor(1, 13);
        // fall through
    case 58:
        LoadRoomActor(2, 4);
        break;
    case 68:
        LoadRoomActor(1, 17);
        break;
    case 69:
        LoadRoomActor(1, 18);
        break;
    case 70:
        LoadRoomActor(1, 16);
        break;
    case 71:
        LoadRoomActor(1, 20);
        break;
    case 72:
        LoadRoomActor(1, 21);
        break;
    case 73:
        LoadRoomActor(1, 19);
        break;
    case 74:
        LoadRoomActor(3, 1);
        break;
    case 75:
        LoadRoomActor(4, 3);
        break;
    case 76:
        LoadRoomActor(2, 5);
        break;
    }

    if (variant == 52) {
        LoadChapterCharacterModel(38);
        LoadMotionSlot(57, 0);
        LoadBaseResidentSlot(gResidentManager, 38);
        if (!taskF4) {
            taskF4 = new ("RoomObject.cpp", 472) RoomActor39;
            tasks->Register(taskF4, 0xD000);
        }
        PushSoundArchiveGroup(Field<void*>(gSoundManager, 0x50), 44, 0);
    }
    if (RoomInfo(room).Group() == 1) {
        LoadChapterCharacterModel(37);
        LoadMotionSlot(71, 0);
        LoadBaseResidentSlot(gResidentManager, 37);
        if (room == 5 && !taskF8) {
            taskF8 = new ("RoomObject.cpp", 488) RoomActor38;
            tasks->Register(taskF8, 0xD000);
        }
    }
    if (room == 40 && !taskFC) {
        taskFC = new ("RoomObject.cpp", 499) RoomChapterTask;
        taskFC->SetChapter(gClock->Chapter());
        tasks->Register(taskFC, 0xD000);
    }
}
