#ifndef GAME_DAY_TIMER_H
#define GAME_DAY_TIMER_H

#include "dolphin/mtx.h"

struct DayTimer {
    s32 Seconds();
    s32 RandomStart(s32 duration, f32 offset);
    f32 Progress(s32 start, s32 duration);
    f32 SunAngle();
};

extern DayTimer* gDayTimer;
extern "C" void CalculateSkyOrbitOffset(DayTimer*, Vec*, f32 angle, f32 distance);

#endif
