#include "game/FrameEvents.h"

#ifndef AWL_HOST
extern "C" GameTime& AddGameTimeHours(GameTime*, u32);
#endif

extern "C" bool IsHybridCrossingDaytime() {
    GameTime time = *gClock;
#ifdef AWL_HOST
    time.AddHours(6);
    return time.Hour() >= 12;
#else
    GameTime shifted = AddGameTimeHours(&time, 6);
    return shifted.Hour() >= 12;
#endif
}
