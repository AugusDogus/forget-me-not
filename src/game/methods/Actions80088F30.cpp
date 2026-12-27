#include "game/AnimalCare.h"
#include "game/BroadcastSchedule.h"
#include "game/FrameEvents.h"

extern "C" {
u8 IsEggIncubationDue(const EggIncubator* timer) {
    return timer->deadline <= *gClock;
}

s16 GetCurrentBroadcastProgram(const BroadcastSchedule* schedule) {
    s32 hour = gClock->Hour();
    if (hour >= 23 || hour <= 4) {
        return schedule->current.mode;
    }
    return schedule->current.program;
}
}
