#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Random.h"

DayTimer* gDayTimer;
static s32 startRange[2] = {0, 0};

s32 DayTimer::Seconds() {
    GameClock* clock = gClock;
    return clock->Second() + (clock->Minute() + clock->Hour() * 60) * 60;
}

s32 DayTimer::RandomStart(s32 duration, f32 offset) {
    s32 delay = startRange[0];
    delay += NextRandom() % (duration / 2 - delay + 1);
    GameClock* clock = gClock;
    s32 now = clock->Second() + (clock->Minute() + clock->Hour() * 60) * 60;
    s32 start = (s32)(now - duration * offset);
    return start + delay;
}

f32 DayTimer::Progress(s32 begin, s32 duration) {
    s32 start = begin;
    // Times more than half a day ahead refer to the previous day.
    GameClock* clock = gClock;
    s32 now = clock->Second() + (clock->Minute() + clock->Hour() * 60) * 60;
    if (start > now + 43200)
        start -= 86400;
    return (f32)(now - start) / (duration / 2);
}

f32 DayTimer::SunAngle() {
    const f32 pi = 3.141592653589793f;
    f32 angle = 2.0f * pi * (Seconds() - 21600.0f) / 86400.0f;
    if (angle >= pi) angle -= 2.0f * pi;
    return angle;
}

extern "C" void CalculateSkyOrbitOffset(DayTimer*, Vec* offset, f32 angle, f32 distance) {
    Mtx orbit, tilt;
    PSMTXRotRad(orbit, 'y', -angle);
    PSMTXRotRad(tilt, 'z', -1.0471976f);
    offset->x = 0.0f;
    offset->y = 0.0f;
    offset->z = distance;
    PSMTXMultVec(orbit, offset, offset);
    PSMTXMultVec(tilt, offset, offset);
}
