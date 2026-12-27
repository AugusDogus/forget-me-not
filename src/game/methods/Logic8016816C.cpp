#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/states/SimpleMotionStates.h"

struct TimedMotionStates : SimpleMotionStates {
    s32 previous;
    u8 pad15C[12];
    u32 elapsed;
    u32 delay;
    bool field170;
    bool field171;
    GameTime end;
    bool field17C;

    Vec Position() const {
        return Field<Vec>(this, 0x100);
    }
};

struct MotionDuration {
    u32 min;
    u32 max;
};

extern "C" {
static MotionDuration motionDurations[] = {
    {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5},
    {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5},
    {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5},
    {5, 5}, {5, 5}, {5, 5}, {5, 5}, {5, 5},
};

void BeginDogMotion(TimedMotionStates* self, s32 state) {
    if (state == 43)
        return;
    const MotionDuration* duration = motionDurations;
    duration += state;
    u32 minutes = duration->min + NextRandom() % (duration->max - duration->min + 1);
    self->end = *gClock;
    self->end.AddMinutes(minutes);
    self->previous = self->state;
    self->state = state;
    (self->*simpleMotionStatesTable[self->state].enter)(0x16);
}
}
