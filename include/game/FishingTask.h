#ifndef GAME_FISHING_TASK_H
#define GAME_FISHING_TASK_H

#include "game/PetSave.h"
#include "game/states/FarmWorkStates.h"

extern "C" s32 CalculateActorPathHeading(PetPose*, Vec);

// The bobber follows the same path as the field actors.
struct BobberMotion : PetPose {
    BobberMotion() : onWater(false) {}

    bool onWater;
    void SetTarget(Vec value) { target = value; }
    void SetDirection(Vec value) {
        direction = value;
        angle = CalculateActorPathHeading(this, value);
    }
    void SetTargetDirection(Vec value) {
        targetDirection = value;
        targetAngle = CalculateActorPathHeading(this, value);
    }
};

struct CastTrajectory {
    Vec position, velocity, acceleration;
    f32 speed;
    bool landed;
    s32 frame, duration;

    CastTrajectory()
        : position(origin), velocity(origin), acceleration(origin), speed(0.2f), landed(true),
          frame(0), duration(0) {}
};

struct FishingTask : FarmWorkStates {
    FishingTask();
    virtual ~FishingTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual void GetTarget(TargetId*);
    virtual s32 Receive(ItemMessage*);

    s32 previousState;
    BobberMotion motion;
    CastTrajectory cast;
    s32 phase, wait;
    bool turn;
    f32 verticalStep, range;

    Vec Position() const { return motion.position; }
};

#endif
