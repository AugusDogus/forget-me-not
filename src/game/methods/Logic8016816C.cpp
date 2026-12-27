#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/states/SimpleMotionStates.h"

#ifdef AWL_HOST
typedef SimpleMotionStates TimedMotionStates;
#else
struct TimedMotionStates : SimpleMotionStates {
    s32 previous;
    u8 pad15C[12];
    u32 hours;
    u32 hourLimit;
    bool pending;
    bool flag;
    GameTime time;
    bool variant;

    Vec Position() const {
        return Field<Vec>(this, 0x100);
    }
};
#endif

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
#ifdef AWL_HOST
    // Rest (37) reads two zero words beyond this table at 0x802C7660 in GYWEE9.
    static const MotionDuration rest = {0, 0};
    duration = state == 37 ? &rest : &motionDurations[state];
#else
    duration += state;
#endif
    u32 minutes = duration->min + NextRandom() % (duration->max - duration->min + 1);
    self->time = *gClock;
    self->time.AddMinutes(minutes);
    self->previous = self->state;
    self->state = state;
    (self->*simpleMotionStatesTable[self->state].enter)(0x16);
}
}
