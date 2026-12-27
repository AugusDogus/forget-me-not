#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FrameEvents.h"
#endif

extern "C" {
#ifndef AWL_HOST
s32 GetGameTimeHour(s32);
s32 GetGameTimeMinute(s32);
s32 GetGameTimeSecond(s32);
extern s32 gClockAlias;
#endif

s32 ShouldLightMapLamps() {
#ifdef AWL_HOST
    const u32 value4 = gClock->Second() + 60 * (gClock->Minute() + 60 * gClock->Hour());
#else
    s32 value;
    s32 value4;

    value = gClockAlias;
    value4 = GetGameTimeSecond(value) + ((GetGameTimeMinute(value) + (GetGameTimeHour(value) * 0x3C)) * 0x3C);
#endif
    if ((value4 < 0x3840) || (value4 > 0x10B30)) {
        return 1;
    }
    return 0;
}
}
