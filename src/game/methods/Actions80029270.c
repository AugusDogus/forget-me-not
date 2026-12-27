#include "dolphin/types.h"

s32 GetPlayerAlternateMotionColumn(s32 arg0, u8 arg1, s32 arg2, s32 arg3) {
    if (arg3 != 0) {
        return 2;
    }
    return arg1 != 0;
}
