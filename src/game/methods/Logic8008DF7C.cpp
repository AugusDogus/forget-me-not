#include "game/BroadcastSchedule.h"
#include "game/FrameEvents.h"
#include "game/Random.h"

extern "C" {
extern s16 lbl_80346ECC, lbl_80346ECE;
}

static inline GameClock* GetTime() {
    return gClock;
}

extern "C" void ScheduleDailyBroadcast(BroadcastSchedule* self) {
    const GameClock* clock = GetTime();
    u32 year = clock->Year();
    u32 season = clock->Season();
    switch (clock->Day()) {
    case 0:
    case 5:
        self->current.channel = 54;
        self->current.segment = 0;
        self->current.program = 0;
        break;
    case 3:
    case 8:
        self->current.channel = 55;
        self->current.segment = 0;
        self->current.program = 1;
        break;
    case 2:
    case 7:
        self->current.channel = 57;
        self->current.segment = 0;
        self->current.program = 3;
        break;
    default:
        self->current.channel = 58;
        self->current.segment = 0;
        self->current.program = 4;
        break;
    }
    s32 index = (year << 2) + season;
    index *= 2;
    index %= 24;
    self->current.offset = index;
    s32 minimum = lbl_80346ECC;
    self->current.nightIndex = minimum + NextRandom() % (lbl_80346ECE - minimum + 1);
    self->current.mode = 2;
}
