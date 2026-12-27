#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/PetController.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/RoomGroup.h"

#ifdef AWL_HOST
namespace CatMotion {
typedef PetPose MotionPose;
typedef VariantMotion MotionActor;
#else
struct MotionSave {
    enum { PositionOffset = 0x29C78 };

    u8 data[PositionOffset];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

struct MotionPose {
    s32 room;
    Vec position;
    Vec direction;
    u8 data1C[0x10];
    Vec targetDirection;
    f32 speed;
    bool active;
    bool enabled;
    u8 field3E[2];
    s32 field40;
    s32 angle;
    s32 targetAngle;
    s32 field4C;
    s32 field50;

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }

    Vec Heading() const {
        return targetDirection;
    }

    void SetPosition(Vec value) {
        position = value;
    }
};

struct MotionActor : VariantMotion {
    u8 data1C8[0x18];
    s32 state;
    s32 field64;
    u32 field68;
    u32 counter;
    u32 interval;
    u32 elapsed;
    u32 limit;
    u8 flags;
    bool expired;
    bool field1FE;
    GameTime time;

    MotionPose& Pose() {
        return *reinterpret_cast<MotionPose*>(&status);
    }

    Vec& Position() {
        return Field<Vec>(this, 0x4C);
    }

    Vec& Direction() {
        return Field<Vec>(this, 0x58);
    }

    MapObjectBase& Collision() {
        return *reinterpret_cast<MapObjectBase*>(fieldC4);
    }

    u8 Mode() const {
        return Field<u8>(this, 0xFC);
    }
};
#endif

extern "C" {
#ifndef AWL_HOST
extern MotionSave* gSaveGame;
extern void* gRuntimeState;
#endif
#ifdef AWL_HOST
const PetSpawn* GetSavedPetSpawn(s32);
#else
MotionPose* GetSavedPetSpawn(s32);
#endif
void SetPetMotionState(MotionActor*, s32, s32, s32);
u8 IsWithinActorPathRadius(MotionPose*, Vec, Vec, f32);
void SelectWeightedCatMotion(MotionActor*);

void SelectNextCatMotion(MotionActor* actor) {
    if (actor->Mode() == 0) {
        SelectWeightedCatMotion(actor);
        return;
    }
    Vec start = actor->Pose().Position();
    Vec target = GetSavedPetSpawn(1)->position;
    const RoomId playerRoom = static_cast<RoomId>(gSaveGame->rooms[0]);
    if (actor->status.room == playerRoom) {
#ifdef AWL_HOST
        if (gRuntimeState->field3F4 && !gRuntimeState->field3F5 &&
#else
        if (Field<u8>(gRuntimeState, 0x3F4) == 1 && !Field<u8>(gRuntimeState, 0x3F5) &&
#endif
            !actor->expired && actor->limit <= actor->elapsed &&
            IsWithinActorPathRadius(&actor->Pose(), start, target, 5.0f) == 1) {
            SetPetMotionState(actor, 17, 10, 10);
        } else {
            SelectWeightedCatMotion(actor);
        }
    }
}
}
#ifdef AWL_HOST
} // namespace CatMotion
#endif
