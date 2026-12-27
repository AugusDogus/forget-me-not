#include "game/AnimalMovement.h"
#include "game/MapWorld.h"
#include "game/SaveDataManager.h"
#include "game/VectorMath.h"

extern "C" void ResetAnimalMovement(AnimalMovement* movement) {
    movement->arrived = true;
    movement->mode = 24;
    movement->stall = 0;
    movement->targetId = -1;
}

extern "C" void SetAnimalMovementObject(AnimalMovement* movement, MapObjectBase* object) {
    movement->object = object;
}

static inline void SetTarget(AnimalMovement* movement, s32 mode, const Vec* target, s32 room, const Vec* position) {
    movement->arrived = false;
    movement->mode = mode;
    CopyVector(&movement->target.position, target);
    movement->room = room;
    CopyVector(&movement->position, position);
}

extern "C" {
void SetAnimalPointTarget(AnimalMovement* movement, const Vec* target, s32 room, const Vec* position) {
    SetTarget(movement, 11, target, room, position);
}

void SetAnimalFollowTarget(AnimalMovement* movement, s32 mode, s32 targetId, s32 room, const Vec* position) {
    movement->arrived = false;
    movement->mode = mode;
    movement->room = room;
    CopyVector(&movement->position, position);
    movement->targetId = targetId;
}

void SetAnimalTargetOnModeChange(AnimalMovement* movement, s32 mode, const Vec* target, s32 room,
                                 const Vec* position, s8 stall) {
    if (movement->mode != mode) {
        SetTarget(movement, mode, target, room, position);
        movement->stall = stall;
    }
}

void SetAnimalGroupTarget(AnimalMovement* movement, const Vec* target, s32 room, const Vec* position) {
    SetTarget(movement, 22, target, room, position);
}

bool IsAnimalStepBlockedByCameraRegion(AnimalMovement* movement, const Vec* next) {
    if (gMapWorld->CameraRegion(movement->room, next) != -1 &&
        (gMapWorld->CameraRegion(movement->room, &movement->position) == -1 ||
         gMapWorld->CameraRegion(movement->room, &movement->target.position) != -1)) {
        s32 mode = movement->mode;
        if (mode == 20 || mode == 21) {
            movement->arrived = true;
        }
        return true;
    }
    return false;
}
}

void AnimalMovement::Serialize(void* data) {
    SaveStream* stream = static_cast<SaveStream*>(data);
    stream->Transfer(&target, sizeof(target));
    stream->Transfer(&speed, sizeof(speed));
    stream->Transfer(&mode, sizeof(mode));
    stream->Transfer(&targetId, sizeof(targetId));
    stream->Transfer(weights, sizeof(weights));
    stream->Transfer(&minDistance, sizeof(minDistance));
    stream->Transfer(&maxDistance, sizeof(maxDistance));
    stream->Transfer(&stall, sizeof(stall));
    stream->Transfer(&position, sizeof(position));
    stream->Transfer(&direction, sizeof(direction));
    stream->Transfer(&room, sizeof(room));
    stream->Transfer(&arrived, sizeof(arrived));
}

extern "C" f32 GetAnimalTargetDistanceSquared(const AnimalMovement* movement) {
    return PSVECSquareDistance(&movement->target.position, &movement->position);
}
