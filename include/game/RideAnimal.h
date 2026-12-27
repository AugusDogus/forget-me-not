#ifndef GAME_RIDE_ANIMAL_H
#define GAME_RIDE_ANIMAL_H

#include "game/AnimalRecord.h"
#include "game/Horse.h"
#include "game/PlayerActor.h"

// The horse state callbacks share the same live actor as the rider.
struct RideAnimal : AnimalActor, TaskLinks {
    enum State { Idle = 3, Riding = 13, GuideTurnDelay = 30 };

    explicit RideAnimal(Horse*);
    virtual ~RideAnimal();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
    virtual s32 CheckPosition(s32, Vec*);

    s32 Kind() const { return data->kind; }
    void Move();
    void UpdateSlope();
    void Pause();
    void SetState(s32);
    void Command(s32);
    s32 NextState();
    void SetRiderMotion(s32 animation);
    static void operator delete(void*);

    struct Jump {
        Vec position, velocity, offset;
        f32 speed;
        bool stopped;
        u32 frame, duration;

        Jump() : position(origin), velocity(origin), offset(origin), speed(0.2f),
                 stopped(true), frame(0), duration(0) {}
    };

    Horse* data;
    s32 state;
    AnimalModel* model;
    AnimationPlayer transform;
    f32 slope;
    AnimalBody linked;
    MapObject object;
    s32 item;
    RuntimeState* view;
    f32 targetSpeed, speed, acceleration;
    Vec velocity;
    AnimalAction action;
    s32 previousState, target, feedId;
    u8 moving;
    GameTime time;
    s32 turn;
    Jump motion;
    f32 jump;
    s32 dialogueStep;
    u8 paused;
    LivestockGuide guide;
    Vec destination;
    s32 changePoint;
    u32 timer;
};

_Static_assert(sizeof(RideAnimal) <= 0x400, "Horse must fit a barn actor slot");

extern "C" {
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void ChangeMotionSequence(MotionSequence*, const MotionStep*);
void SetMotionSequenceSpeed(MotionSequence*, f32);
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
}

inline void RideAnimal::SetRiderMotion(s32 animation) {
    ActionState selector;
    ChangeMotionSequence(view->field3E8, SelectPlayerActionMotion(&selector, animation, 53, 0, 0, 4, 0));
}

#endif
