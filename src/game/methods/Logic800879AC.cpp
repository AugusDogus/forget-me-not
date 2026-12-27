#include "game/Field.h"
#include "game/State.h"
#include "game/Virtual.h"
#include "dolphin/mtx.h"
#include "game/MapObject.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#include "game/Scene.h"
#endif

struct ActorPlacement {
    s32 room;
    Vec position;
    Vec heading;
};

#ifndef AWL_HOST
struct ActorPositions {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};
#endif

struct ChangeRequest {
    Vec position;
    Vec direction;
    s32 mode;
};

extern "C" {
#ifdef AWL_HOST
s32 HandleAnimalPlacementEvent(AnimalActor* actor, AnimalMessage* event, s32 id) {
    if (event->kind != 31 && event->kind != 34) {
        return 3;
    }
    const ActorPlacement* placement = reinterpret_cast<const ActorPlacement*>(event->data);
    Vec position = placement->position;
    if (!actor->CheckPosition(placement->room, &position)) {
        return 3;
    }
    actor->SetLocation(placement->room, &position);
    actor->direction = placement->heading;
    gSaveGame->rooms[id] = placement->room;
    gSaveGame->positions[id] = position;
    gSaveGame->directions[id] = placement->heading;
    return 0;
}
#else
extern ActorPositions* gSaveGame;
bool SetActorLocation(void*, s32, const Vec*);

s32 HandleAnimalPlacementEvent(u8* actor, StateEvent* event, s32 id) {
    if (event->kind != 31 && event->kind != 34) {
        return 3;
    }
    const ActorPlacement* placement = Field<const ActorPlacement*>(event, 8);
    ActorPositions* save = gSaveGame;
    s32 room = placement->room;
    Vec position;
    Vec heading;
    position = placement->position;
    heading = placement->heading;
    if (!reinterpret_cast<Method2<0x10, 0x30, bool, s32, Vec*>*>(actor)->Invoke(room, &position)) {
        return 3;
    }
    SetActorLocation(actor + 0x30, room, &position);
    Field<Vec>(actor, 0x58) = heading;
    save->rooms[id] = room;
    save->positions[id] = position;
    save->headings[id] = heading;
    return 0;
}
#endif

void SetLivestockGuideRequest(ChangeRequest* current, const ChangeRequest* next) {
    *current = *next;
}
}

namespace {
struct Transition {
    Vec position;
    Vec direction;
    s32 mode;
    s32 elapsed;
    s32 turns;
};

#ifndef AWL_HOST
struct TargetId {
    s32 kind;
    s32 index;
};
#endif
} // namespace

struct ItemGroups;
extern ItemGroups* gItemGroups;

extern "C" {
extern void* gSoundManager;
#ifndef AWL_HOST
extern void* gEventManager;
extern void* gSceneController;
#endif
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, TargetId*, Vec*, Vec*, s32*, s32, u32, const Vec*,
               const Vec*, f32, f32, f32);
s32 PlayPositionalSoundEffect(void*, u16, const Vec*, s32, s32, u32*, f32);

void AdvanceLivestockGuide(Transition* self, MapObjectBase* body, Vec* outPosition, Vec* outDirection,
                 const Vec* position, const Vec* direction) {
    s32 turn;
    switch (self->mode) {
    case 7:
        CopyVector(outPosition, position);
        CopyVector(outDirection, direction);
        return;
    default: {
        PSVECDistance(position, &self->position);
        Vec step, point;
        CopyVector(&step, &self->direction);
        CopyVector(outDirection, &step);
        PSVECScale(&step, &step, 0.05f);
        PSVECAdd(position, &step, &point);
        body->Move(&point, position, &point);
        CopyVector(outPosition, &point);
        return;
    }
    case 2:
    case 5:
        turn = -1;
        break;
    case 3:
    case 4:
        turn = 1;
        break;
    }
    Mtx rotation;
    Vec heading;
    f32 distance = SquareRoot(PSVECSquareDistance(position, &self->position));
    PSMTXRotRad(rotation, 'y', turn * (0.017453292f * distance));
    CopyVector(&heading, direction);
    PSMTXMultVec(rotation, &heading, &heading);
    CopyVector(outDirection, &heading);
    CopyVector(outPosition, position);
}

u8 FindLivestockGuideExit(Transition* self, u8 allowDoors, s32* outId, Vec* outPosition, Vec* outDirection,
               const Vec* position, const Vec* direction, const s32* room) {
    if (self->mode != 1) {
        return 0;
    }
    Mtx rotation;
    Vec point, heading, offset;
    TargetId target;
    s32 actor, kind, mode;
    kind = 6;
    target.kind = -1;
    target.index = -1;
    if (!FindNearestActorTarget(gItemGroups, &actor, &kind, &target, &point, &heading, &mode, *room, 0,
                     position, direction, 0.785398163f, 0.0f, 3.0f)) {
        return 0;
    }
    if (target.kind != 30) {
        return 0;
    }
    s32 id = target.index;
    if (id != 3 && id != 45 && id != 49 && id != 50 && id != 48 && id != 6) {
        return 0;
    }
    if ((id == 48 || id == 6) && !allowDoors) {
        return 0;
    }
    PSVECScale(&heading, &offset, 1.5f);
    PSVECAdd(&point, &offset, &offset);
    Vec reverse = heading;
    PSMTXRotRad(rotation, 'y', 3.1415927f);
    PSMTXMultVec(rotation, &reverse, &reverse);
    *outId = id;
    CopyVector(outPosition, &offset);
    CopyVector(outDirection, &reverse);
    return 1;
}

void TurnLivestockGuide(Transition* self, Vec* output, const Vec* heading) {
    Mtx rotation;
    Vec direction;
    CopyVector(&direction, heading);
    PSMTXRotRad(rotation, 'y', 0.15707964f);
    PSMTXMultVec(rotation, &direction, &direction);
    CopyVector(output, &direction);
    ++self->turns;
    ++self->elapsed;
}

s32 PlayAnimalSoundInCurrentRoom(u16 sound, s32 room, const Vec* point, s32 volume, s32 pan, u32* output, f32 range) {
#ifdef AWL_HOST
    if (!gEventManager->script.Idle() || room != gSceneController->currentMode) {
        return -1;
    }
    switch (gSceneController->currentScene) {
#else
    void* state = gEventManager;
    u8 idle = 0;
    if (Field<s32>(state, 0x680) == -1 && Field<s32>(state, 0x58C) == 0) {
        idle = 1;
    }
    if (!idle) {
        return -1;
    }
    if (room != Field<s32>(gSceneController, 0x68)) {
        return -1;
    }
    switch (Field<s32>(gSceneController, 0x5C)) {
#endif
    case 28:
    case 29:
    case 30:
    case 39:
        return -1;
    }
    return PlayPositionalSoundEffect(gSoundManager, sound, point, volume, pan, output, range);
}
}
