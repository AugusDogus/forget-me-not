#include "game/Field.h"

extern "C" {
s32 GetFrameClockMilliseconds();

bool IsMotionSequenceComplete(void* self) {
    u32 value;

    value = Field<u32>(self, 0x28);
    if (value != 0) {
        return value <= Field<u32>(self, 0x2C);
    }
    if (Field<u32>(self, 0x24) != 0) {
        return Field<u32>(self, 0x24) <= GetFrameClockMilliseconds();
    }
    if ((s32)(((u32)*Field<u32*>(self, 0) >> 0xAU) & 3) == 1) {
        return 0U;
    }
    return Field<bool>(self, 0x20);
}
}
