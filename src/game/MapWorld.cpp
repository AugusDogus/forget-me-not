#include "game/MapWorld.h"
#include "game/MapResources.h"
#include "game/Field.h"
#include "game/VectorMath.h"

extern Vec triggerStart;
extern Vec triggerEnd;
extern void* gSceneController;
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
extern void* gRuntimeState;
#endif

MapWorld* gMapWorld;
MapResources* gMapResources;
s32 groundKind;
s32 triggerRoom;
extern const f32 defaultGroundHeight = 0.0f;

void MapWorld::Reset() {
    gMapResources->Reset();
    ClearObjects();
    ClearLinked();
    ClearExtra();
    groundKind = 0;
}

void MapWorld::Release() {
    gMapResources->Release();
    ClearObjects();
}

void MapWorld::Load(void* data, s32 kind) {
    gMapResources->Load(data, kind);
}

void MapWorld::LoadAll() {
    gMapResources->LoadAll();
}

void MapWorld::SetGround(s32 kind) {
    groundKind = kind;
}

bool MapWorld::Ready(s32 kind) {
    return gMapResources->Ready(kind);
}

f32 MapWorld::GroundHeight(Vec* point) {
    return gMapResources->Data(groundKind)->Height(point);
}

f32 MapWorld::RoomHeight(s32 room, Vec* point) {
    s32 kind = GroundForRoom(room);
    if (kind != 18) {
        return gMapResources->Data(kind)->Height(point);
    }
    return defaultGroundHeight;
}

bool MapWorld::OnGround(const Vec* point) {
    return gMapResources->Data(groundKind)->Contains(point, CollisionRecord::AllSurfaces);
}

f32 MapWorld::CameraHeight(Vec* point) {
    return gMapResources->Data(1)->Height(point);
}

bool MapWorld::InObjectArea(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (!gMapResources->Loaded(2)) {
        return false;
    }
#ifdef AWL_HOST
    if (gSaveGame->facility0) {
#else
    if (Field<bool>(gSaveGame, 0x299A4)) {
#endif
        return gMapResources->Data(2)->Contains(point, 2);
    }
    return false;
}

bool MapWorld::InFieldObstacles(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (!gMapResources->Loaded(2)) {
        return false;
    }
    u32 mask = 0;
    mask |= 0x80;
#ifdef AWL_HOST
    if (gSaveGame->facility0) {
#else
    if (Field<bool>(gSaveGame, 0x299A4)) {
#endif
        mask |= 2;
    }
    return gMapResources->Data(2)->Contains(point, mask);
}

bool MapWorld::MoveInField(Vec* result, const Vec* from, const Vec* to, u32 flags, u32 options, f32 radius) {
    if (!gMapResources->Loaded(2)) {
        CopyVector(result, to);
        return false;
    }
    u32 mask = 0;
    mask |= 1;
#ifdef AWL_HOST
    if (options & 0x40) {
        mask |= 0x80;
        if (gSaveGame->facility0) mask |= 2;
    }
    if (options & 0x100) mask |= 0x400;
    if (options & 0x200) mask |= 0x1000;
    if (gSaveGame->facility1) mask |= 4;
    mask |= gSaveGame->facility2 ? 8 : 0x40;
    if (gSaveGame->flag299A8) mask |= 0x10;
    if (gSaveGame->flag299A9) mask |= 0x20;
    if (gRuntimeState->field3F3) mask |= 0x100;
    if (AwlFishingActive()) mask |= 0x200;
    if (gSaveGame->calfAreaActive) mask |= 0x800;
#else
    void* save = gSaveGame;
    void* state = gRuntimeState;
    if (options & 0x40) {
        mask |= 0x80;
        if (Field<bool>(save, 0x299A4)) {
            mask |= 2;
        }
    }
    if (options & 0x100) {
        mask |= 0x400;
    }
    if (options & 0x200) {
        mask |= 0x1000;
        if (Field<bool>(save, 0x299A6)) {
            mask |= 0x1000;
        }
    }
    if (Field<bool>(save, 0x299A5)) mask |= 4;
    u8 active = Field<bool>(save, 0x299A6);
    if (active) mask |= 8;
    if (Field<bool>(save, 0x299A8)) mask |= 0x10;
    if (Field<bool>(save, 0x299A9)) mask |= 0x20;
    if (!active) mask |= 0x40;
    if (Field<bool>(state, 0x3F3)) mask |= 0x100;
    if (Field<bool>(state, 0x3F1)) mask |= 0x200;
    if (Field<bool>(save, 0x299AF)) mask |= 0x800;
#endif
    return gMapResources->Data(2)->Move(result, from, to, mask, flags, radius);
}

u32 MapWorld::GroundFlags(const Vec* point) {
    CollisionRecord record;
    Vec triangle[3];
    u32 flags;
    if (!gMapResources->Loaded(groundKind)) {
        return 0;
    }
    gMapResources->Data(groundKind)->Select(&record, point);
    if (record.Locate(point, triangle, &flags)) {
        return flags;
    }
    return 0;
}

bool MapWorld::SetTriggerPath(s32 room, const Vec* from, const Vec* to) {
    triggerRoom = room;
    triggerStart = *from;
    triggerEnd = *to;
    return true;
}

bool MapWorld::Triggered(u32 index) {
    Vec* from = &triggerStart;
    Vec* to = &triggerEnd;
    MapEntry* entry = gMapResources->RoomEntry(triggerRoom);
    if (!entry) {
        return false;
    }
    switch (entry->Kind(index)) {
    case 0: return entry->Contains(index, from);
    case 1: return entry->Crosses(index, from, to, 0);
    case 2: return entry->Crosses(index, from, to, 1);
    case 3: return entry->Crosses(index, from, to, 2);
    }
    return false;
}

bool MapWorld::CanFish(const Vec* point) {
    if (gMapResources->Loaded(8)) {
        return gMapResources->Data(8)->Contains(point, CollisionRecord::AllSurfaces);
    }
    return false;
}

s32 MapWorld::FishingArea(Vec* point) {
    CollisionRecord record;
    Vec triangle[3];
    u32 flags;
    if (!gMapResources->Loaded(8)) {
        return 5;
    }
    gMapResources->Data(8)->Select(&record, point);
    if (!record.Nearest(point, triangle, &flags)) {
        return 5;
    }
    switch ((s32)flags) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 3;
    case 3: return 2;
    default: return 5;
    }
}

f32 MapWorld::WaterHeight(Vec* point) {
    if (gMapResources->Loaded(8)) {
        return gMapResources->Data(8)->Height(point);
    }
    return defaultGroundHeight;
}

void MapWorld::ClampFishingPoint(Vec* result, const Vec* point) {
    if (!gMapResources->Loaded(8)) {
        CopyVector(result, point);
        return;
    }
    gMapResources->Data(8)->Constrain(result, point, point, true, 0.0f);
}

Vec MapWorld::ListenerPosition(u32 room) {
    return gMapResources->ListenerPosition(room);
}
