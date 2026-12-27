#include "game/MapResources.h"
#include "game/MapObject.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

Vec resourceNorth = axisNorth;
Vec resourceSouth = axisSouth;
Vec resourceWest = axisWest;
Vec resourceEast = axisEast;

MapObject stalls[8];
MapObject stallStates[2][8];
MapObject extraObject;
MapCollisionSlot resourceSlots[15];
MapSoundArchive soundArchive;
FieldCollisionArchive fieldCollisionArchive;
RoomCollisionArchive roomCollisionArchive;
MapEntryArchive roomEntryArchive;
MapListeners listeners;
s32 lbl_803490D0;

const SoundRow soundRows[21] = {
    {0, 3}, {1, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 1},
    {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1}, {7, 1}, {8, 1},
    {9, 1}, {10, 1}, {11, 2}, {12, 2}, {13, 2}, {14, 1}, {15, 1},
};

const u32 stallOrder[8] = {3, 7, 2, 6, 1, 5, 0, 4};

s32 roomCollisionIds[82] = {
    -1, -1, -1, 40, -1, 41, 42, 52, -1, 53, 49, -1,
    44, -1, -1, -1, -1, -1, -1, 51, 10, -1, -1, 43,
    -1,  9, -1, -1, -1, -1, -1, 12, 11,  6, 13,  7,
    14, -1, -1, -1,  0, -1, -1,  8, -1, 45, 46, 47,
    -1, 48, 52, 50, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1,  1,  2,  3,  4,  5,
};

s32 roomEntries[82] = {
    -1, 55, -1,  0,  4,  6,  8,  9, 14, 11, 15, 13,
    12, 17, 45, 43, 42, 44, 28, 29, 22, 23, 24, 25,
    26, 27, 48, 36, 37, 38, 39, 40, 41, 30, 31, 32,
    33, 34, 35, 46, 49, 47, 19, 20, 21,  1,  2,  3,
     5,  7, 10, 16, 18, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, 50, 51, 52, 53, 54,
};

s32 roomListeners[53] = {
    -1, -1, -1,  0,  0,  0,  0,  1,  5,  2,  6,  4,
     3,  7, 19, 17, 16, 18, 11, 11, 10, 10, 10, 10,
    10, 10, 22, 15, 15, 15, 15, 15, 15, 12, 12, 13,
    13, 14, 14, 20, 23, 21,  8,  9,  9,  0,  0,  0,
     0,  0,  1,  6,  7,
};

const char* groundPaths[2] = {"jimen-move.col", "jimen1-move.col"};
const char* objectPaths[6] = {
    "mapobj.col", "mapobj2.col", "mapobj3.col", "mapobj4.col", "mapobj5.col", "mapobj5.col",
};

char mapIntersectionError[] = "far intersect failed\n";

s32 MapResources::RoomVariant(s32 room) {
    s32 chapter = gClock->Chapter();
    switch (room) {
    case 3:
        switch (chapter) {
        default:
        case 0:
            room = 3;
            break;
        case 1:
            room = 45;
            break;
        case 2:
            room = 46;
            break;
        case 3:
        case 4:
        case 5:
            room = 47;
            break;
        }
        break;
    case 4:
        switch (chapter) {
        default:
        case 0:
        case 1:
        case 2:
            room = 4;
            break;
        case 3:
        case 4:
        case 5:
            room = 48;
            break;
        }
        break;
    case 5:
        switch (chapter) {
        default:
        case 0:
        case 1:
        case 2:
            room = 5;
            break;
        case 3:
        case 4:
        case 5:
            room = 49;
            break;
        }
        break;
    case 7:
#ifdef AWL_HOST
        if (gSaveGame->facility2) {
#else
        if (Field<bool>(gSaveGame, 0x299A6)) {
#endif
            room = 50;
        }
        break;
    case 10:
#ifdef AWL_HOST
        if (gSaveGame->facility1) {
#else
        if (Field<bool>(gSaveGame, 0x299A5)) {
#endif
            room = 51;
        }
        break;
    case 13:
#ifdef AWL_HOST
        if (gSaveGame->flag299AE) {
#else
        if (Field<bool>(gSaveGame, 0x299AE)) {
#endif
            room = 52;
        }
        break;
    case 40:
        switch (chapter) {
        default:
            room = 40;
            break;
        case 1:
            room = 77;
            break;
        case 2:
            room = 78;
            break;
        case 3:
            room = 79;
            break;
        case 4:
            room = 80;
            break;
        case 5:
            room = 81;
            break;
        }
        break;
    }
    return room;
}

MapResource* MapResources::Resource(s32 kind) {
    switch (kind) {
    default:
        return &resourceSlots[kind];
    case 4:
        return &soundArchive;
    case 6:
        return &fieldCollisionArchive;
    case 13:
        return &roomCollisionArchive;
    case 7:
        return &roomEntryArchive;
    case 9:
        return &listeners;
    }
}

void MapResources::Reset() {
    for (s32 i = 0; i < 15; ++i) {
        MapResource* entry = Resource(i);
        entry->file.buffer = 0;
        entry->file.ready = 0;
        entry->file.useBlock = 0;
        entry->Reset();
    }
    lbl_803490D0 = 0;
}

void MapResources::Load(void* data, s32 kind) {
    Resource(kind)->Load(data);
}

void MapResources::Open(const char* path, s32 kind) {
    MapResource* entry = Resource(kind);
    if (gFiles->Exists(path)) {
        entry->file.buffer = gFiles->Load(path);
        entry->Load(entry->file.buffer);
    }
}

void MapResources::LoadAll() {
#ifdef AWL_HOST
    const char* ground = groundPaths[(u8)gSaveGame->facility0];
#else
    const char* ground = groundPaths[(u8)Field<bool>(gSaveGame, 0x299A4)];
#endif
    Open("maperase.col.arc", 6);
    Open("mapse.col.arc", 4);
    Open(ground, 10);
    Open("maplocal1.col", 11);
    Open("maplocal2.col", 12);
    Open(objectPaths[gClock->Chapter()], 2);
    Open("roomobj.col.arc", 13);
    Open("trigger.spl", 7);
    Open("fishing.col", 8);
    Open("listener.oqt", 9);
    SetupObjects();
}

void MapResources::Release() {
    for (s32 i = 0; i < 15; ++i) {
        MapResource* entry = Resource(i);
        entry->Release();
        if (entry->file.buffer) {
            gFiles->Release(entry->file.buffer);
            entry->file.buffer = 0;
        }
    }
    ReleaseObjects();
}

bool MapResources::Ready(s32 kind) {
    return Resource(kind)->Ready();
}

CollisionRecord* MapResources::Collision(u32 index, s32 group) {
    switch (group) {
    case 0:
    default:
        return fieldCollisionArchive.collisions.Get(index);
    case 1:
        return roomCollisionArchive.collisions.Get(index);
    case 2:
        return soundArchive.collisions.Get(index);
    }
}

CollisionLayer* MapResources::Data(s32 kind) {
    return &static_cast<MapCollisionSlot*>(Resource(kind))->layer;
}

bool MapResources::Loaded(s32 kind) {
    return static_cast<MapCollisionSlot*>(Resource(kind))->layer.data != 0;
}

MapSoundTable* MapResources::Sounds() {
    return soundArchive.table;
}

MapEntry* MapResources::RoomEntry(s32 room) {
    if (!roomEntryArchive.ready) {
        return 0;
    }
    MapEntryList* entries;
    s32 index = roomEntries[room];
    if (index == -1) {
        return 0;
    }
    entries = roomEntryArchive.entries;
    if ((u32)index >= entries->Count()) {
        return 0;
    }
    return entries->At(index);
}

struct ListenerCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    ListenerCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        stack[0].branch = 0;
        depth = 0;
        stack[0].node = root;
        offset = 0;
    }

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return 0;
        }
        return stack[depth].node;
    }

    void Pop() {
        ObjectNode* node = stack[depth].node;
        if (node->Leaf()) {
            offset += node->count;
        }
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
    }

    void Next() {
        while (depth >= 0) {
            Frame& frame = stack[depth];
            while (frame.branch < 4) {
                ObjectNode* child = frame.node->Child(frame.branch);
                if (child) {
                    Push(child);
                    return;
                }
                ++frame.branch;
            }
            Pop();
        }
    }
};

Vec MapResources::ListenerPosition(u32 room) {
    if (!listeners.ready) {
        return origin;
    }
    if (room >= 53) {
        return origin;
    }
    s32 id = roomListeners[room];
    if (id == -1) {
        return origin;
    }
    ListenerCursor cursor;
    for (cursor.Begin(&listeners.tree->data->root); cursor.depth >= 0; cursor.Next()) {
        if (cursor.stack[cursor.depth].node->Leaf()) {
            ObjectNode* node = cursor.Current();
            for (u32 i = 0; i < node->count; ++i) {
                const ObjectPoint* point = node->Point(i);
                if (point->id == id) {
                    Vec position;
                    PSMTXMultVec(point->transform, &origin, &position);
                    return position;
                }
            }
        }
    }
    return origin;
}

CollisionRecord* MapResources::RoomCollision(s32 room) {
    s32 index = roomCollisionIds[RoomVariant(room)];
    if (index != -1) {
        return roomCollisionArchive.collisions.Get(index);
    }
    return 0;
}

#ifndef AWL_HOST
struct BarnSave {
    u8 field00[0x123D0];
    Barn barn;

    const Barn& GetBarn() const { return barn; }
};

static inline const BarnSave* GetBarnSave() {
    return static_cast<const BarnSave*>(gSaveGame);
}
#endif

void MapResources::SetupObjects() {
    unsigned int i;
#ifdef AWL_HOST
    const SaveGame* save = gSaveGame;
#else
    const BarnSave* save = GetBarnSave();
#endif
    for (i = 0; i < 8L; ++i) {
        MapObject& object = stalls[i];
        object.Bind(stallOrder[i] + 15, 1);
        object.Place(7);
#ifdef AWL_HOST
        object.enabled = save->barn.stalls[i].enabled;
#else
        object.enabled = save->GetBarn().Enabled(i);
#endif
    }
    for (u32 mode = 0; mode < 2; ++mode) {
        for (i = 0; i < 8L; ++i) {
            MapObject* object;
            (object = &stallStates[mode][i])->Bind(stallOrder[i] + (mode * 8 + 24), 1);
            object->Place(7);
#ifdef AWL_HOST
            const s8 active = save->barn.stalls[i].mode == (mode ? 1 : 0);
#else
            const s8 active = save->GetBarn().Mode(i) == (mode ? 1 : 0);
#endif
            object->enabled = active;
        }
    }
#ifdef AWL_HOST
    extraObject.enabled = save->flag299AE;
#else
    extraObject.enabled = Field<u8>(save, 0x299AE);
#endif
    extraObject.SetGroup(4);
    extraObject.Bind(23, 1);
    extraObject.Place(13);
}

void MapResources::ReleaseObjects() {
    u32 i, mode;
    for (i = 0; i < 8; ++i) {
        stalls[i].Unload();
    }
    for (mode = 0; mode < 2; ++mode) {
        for (i = 0; i < 8; ++i) {
            stallStates[mode][i].Unload();
        }
    }
    extraObject.Unload();
}

#include "game/MapObject.inl"

LinkedMapObject::~LinkedMapObject() {}

inline ObjectTree::~ObjectTree() {}

void MapListeners::Release() {
    if (ready) {
        ready = false;
        delete tree;
    }
}

bool MapListeners::Ready() const {
    return ready;
}
