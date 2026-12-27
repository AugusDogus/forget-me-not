#include "game/Field.h"
#ifdef AWL_HOST
#include "game/GameTime.h"
#endif

extern "C" {
#ifdef AWL_HOST
u32 GetGameTimeDay(const GameTime*);
u32 GetGameTimeHour(const GameTime*);
extern const GameTime* gClockAlias;
#else
s32 GetGameTimeDay(s32);
s32 GetGameTimeHour(s32);
extern s32 gClockAlias;
#endif

s32 GetCurrentBroadcastSlot() {
#ifdef AWL_HOST
    const GameTime* value;
#else
    s32 value;
#endif
    s32 value2;
    s32 value3;
    s32 value4;
    s32 value5;
    u32 value6;
    u32 value7;

    value = gClockAlias;
    value5 = 0;
    value6 = GetGameTimeDay(value);
    value7 = value6 >> 0x1FU;
    value2 = ((value6 & 1) ^ value7) - value7;
    value3 = GetGameTimeHour(value);
    if ((value3 >= 5) && (value3 <= 0xB)) {
        value4 = 0;
    } else if ((value3 >= 0xC) && (value3 <= 0x16)) {
        value4 = 1;
    } else {
        value4 = 2;
    }
    if ((s32)value6 == 9) {
        switch (value4) {
        case 0:
            value5 = 6;
            break;
        case 1:
            value5 = 7;
            break;
        case 2:
            value5 = 8;
            break;
        }
    } else if (value2 > 0) {
        switch (value4) {
        case 0:
            value5 = 0;
            break;
        case 1:
            value5 = 1;
            break;
        case 2:
            value5 = 2;
            break;
        }
    } else {
        switch (value4) {
        case 0:
            value5 = 3;
            break;
        case 1:
            value5 = 4;
            break;
        case 2:
            value5 = 5;
            break;
        }
    }
    return value5;
}
}
