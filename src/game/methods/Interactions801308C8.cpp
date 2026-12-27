#include "game/Field.h"

extern "C" {
s32 GetGameTimeHour(s32);
s32 GetGameTimeMinute(s32);
s32 GetGameTimeSecond(s32);
extern s32 gClockAlias;

s32 ShouldLightMapLamps() {
    s32 value;
    s32 value4;

    value = gClockAlias;
    value4 = GetGameTimeSecond(value) + ((GetGameTimeMinute(value) + (GetGameTimeHour(value) * 0x3C)) * 0x3C);
    if ((value4 < 0x3840) || (value4 > 0x10B30)) {
        return 1;
    }
    return 0;
}
}
