#include "game/FrameEvents.h"

extern "C" GameTime& AddGameTimeHours(GameTime*, u32);

extern "C" bool IsHybridCrossingDaytime() {
    GameTime time = *gClock;
    GameTime shifted = AddGameTimeHours(&time, 6);
    return shifted.Hour() >= 12;
}
