#include "dolphin/types.h"

extern "C" bool CompareEventPropertyValue(s32 value, u32 comparison, u16 expected) {
    if (value == expected) {
        return (comparison & 1) != 0;
    }
    if (comparison == 0) {
        return true;
    }
    if (value < expected) {
        return (comparison & 2) != 0;
    }
    return (comparison & 4) != 0;
}
