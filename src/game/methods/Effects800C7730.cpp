#include "game/Field.h"

extern "C" {
u32 GetNextCattleGrowthKind(u32* self) {
    u32 value;

    value = *self;
    switch (value) {
    case 2:
        return 0U;
    case 3:
        return 1U;
    case 8:
        return 6U;
    case 9:
        return 7U;
    case 14:
        return 0xCU;
    case 15:
        return 0xDU;
    case 20:
        return 0x12U;
    case 21:
        return 0x13U;
    case 4:
        return 2U;
    case 5:
        return 3U;
    case 10:
        return 8U;
    case 11:
        return 9U;
    case 16:
        return 0xEU;
    case 17:
        return 0xFU;
    case 22:
        return 0x14U;
    case 23:
        return 0x15U;
    default:
        return *self;
    }
}
}
