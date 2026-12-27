#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/RoomGroup.h"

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
    Vec heading;
    f32 speed;
    bool active;
    bool field3D;
    u8 field3E[2];
    s32 field40;
    s32 angle;
    s32 targetAngle;
    s32 field4C;
    s32 target;

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }

    Vec Heading() const {
        return heading;
    }

    void SetPosition(Vec value) {
        position = value;
    }
};

struct MotionActor : VariantMotion {
    u8 data1C8[0x18];
    s32 state;
    s32 nextState;
    u32 affinity;
    u32 counter;
    u32 limit;
    u32 threshold;
    u32 elapsed;
    u8 flags;
    bool busy;
    bool field1FE;
    GameTime waitUntil;

    MotionPose& Pose() {
        return *reinterpret_cast<MotionPose*>(&field188);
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

extern "C" {
extern MotionSave* gSaveGame;
extern void* gRuntimeState;
MotionPose* GetSavedPetSpawn(s32);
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
    if (actor->field188 == playerRoom) {
        if (Field<u8>(gRuntimeState, 0x3F4) == 1 && !Field<u8>(gRuntimeState, 0x3F5) &&
            !actor->busy && actor->elapsed <= actor->threshold &&
            IsWithinActorPathRadius(&actor->Pose(), start, target, 5.0f) == 1) {
            SetPetMotionState(actor, 17, 10, 10);
        } else {
            SelectWeightedCatMotion(actor);
        }
    }
}
}
