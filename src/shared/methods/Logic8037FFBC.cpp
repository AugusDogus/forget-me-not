#include "game/ActorModel.h"
#include "game/DayTimer.h"
#include "game/Field.h"
#include "game/Frame.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/RoomObjects.h"
#include "game/Task.h"
#include "game/WorldLighting.h"
#ifdef AWL_HOST
#include "game/RoomFacility.h"
#include "game/FieldActor.h"
#include "sdk/boot.h"
#include "sdk/modules.h"
#endif

#ifndef AWL_HOST
inline RoomPieceFlag::~RoomPieceFlag() {}
#endif

extern "C" {
extern void* gParticleManager;
f32 CalculateDaylightStrength(DayTimer*);
void UpdateParticleSystem(void*, s32);
}

s32 RoomObject::BeginUpdate(u32 events) {
    s32 id;
    u8 alpha = 255.0f * CalculateDaylightStrength(gDayTimer);
    RoomPieces* pieces = gRoomObjects;
    for (id = 0x1C4; id <= 0x1CE; ++id) {
        RoomPiece* piece = FindRoomObjectById(pieces, id);
        if (piece) {
            piece->alpha = alpha;
        }
    }
    if (geometry) {
        geometry->BeginUpdate(events);
    }
    if (enabled) {
        UpdateParticleSystem(gParticleManager, 0);
    }
    gTasks->DrawQueue::Register(this, 0x9001);

    u32 phase = GetFrameTime() % 2000;
    if (phase >= 1000) {
        phase = 2000 - phase;
    }
    u8 pulse = 31 + phase * 224 / 1000;
    for (s32 pulseId = 0xCA; pulseId <= 0xCB; ++pulseId) {
        RoomPiece* piece = FindRoomObjectById(pieces, pulseId);
        if (piece) {
            piece->alpha = pulse;
            piece->flags[2].Set();
            piece->flags[3].Set();
            piece->flags[1].Clear();
        }
    }
    return 0;
}

struct RoomActorManager;

struct RoomActorHandle {
    virtual void Release() = 0;
};

extern "C" {
extern RoomActorManager* gResidentManager;
extern void* gSoundManager;
void DeleteRoomEntries(RoomObject*);
void ClearDigGroundTiles(RoomChapterTask*);
void DeleteAnimalActors(RoomList*);
void ReleaseMotionSlot(s32);
void ReleaseAlternateCharacterModels();
void ReleaseResidentModelVariants(RoomActorManager*);
void ReleaseChapterCharacterModel(s32);
RoomActorHandle* FindSelectedResidentModel(RoomActorManager*, s32, s32);
u16 GetTopSoundGroupId(void*);
void PopSoundArchiveGroup(void*);

void ReleaseRoomResources(RoomObject* self) {
    self->mapEnv->Release();
    self->roomEnv->Release();
    gMapWorld->Release();

    if (self->models) {
        for (u32 entry = 13, i = 0; entry < self->archive.handle.entryNum; entry += 2, ++i) {
            ReleaseModel(&self->models[i]);
        }
        delete[] self->models;
        self->models = 0;
    }
    delete[] self->animations;
    self->animations = 0;

    if (self->resource) {
        for (u16 i = 0; i < self->resource->Count(); ++i) {
            ReleaseDisplayObject(&self->instances[i]);
        }
        delete[] self->instances;
        self->instances = 0;
        DestroyGplHandle(&self->resource);
        self->resource = 0;
    }

#ifdef AWL_HOST
    while (self->changes.head.next != &self->changes.tail) {
        delete self->changes.head.next->value;
    }
#else
    DeleteAnimalActors(&self->changes);
#endif
#ifdef AWL_HOST
    while (self->entries.head.next != &self->entries.tail) {
        delete self->entries.head.next->value;
    }
#else
    DeleteRoomEntries(self);
#endif
    self->archive.Close();

    RoomActorManager* actors = Singleton<RoomActorManager, &gResidentManager>::Instance();
    for (s32 i = 0; i < 22; ++i) {
        ReleaseMotionSlot(lbl_1_rodata_1C70[i]);
    }
    ReleaseAlternateCharacterModels();
    ReleaseResidentModelVariants(actors);
    if (self->taskF4) {
        delete self->taskF4;
        self->taskF4 = 0;
    }

    ReleaseMotionSlot(0x39);
    ReleaseChapterCharacterModel(0x26);
    FindSelectedResidentModel(actors, 0x26, 0)->Release();

#ifdef AWL_HOST
    void* sound = AwlGetSoundArchives(gSoundManager);
    if (GetTopSoundGroupId(sound) == 0x2C) {
        PopSoundArchiveGroup(sound);
    }
#else
    void* sound = gSoundManager;
    if (GetTopSoundGroupId(Field<void*>(sound, 0x50)) == 0x2C) {
        PopSoundArchiveGroup(Field<void*>(sound, 0x50));
    }
#endif

    ReleaseMotionSlot(0x47);
    ReleaseChapterCharacterModel(0x25);
    FindSelectedResidentModel(actors, 0x25, 0)->Release();

    if (self->taskF8) {
        delete self->taskF8;
        self->taskF8 = 0;
    }
    if (self->taskFC) {
#ifdef AWL_HOST
        AwlClearRoomChapterTask(self->taskFC);
#else
        ClearDigGroundTiles(self->taskFC);
#endif
        delete self->taskFC;
        self->taskFC = 0;
    }
}
}
