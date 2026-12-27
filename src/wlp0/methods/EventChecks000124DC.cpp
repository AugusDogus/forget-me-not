#include "game/Field.h"

extern "C" {
s32 BlinkBoardPauseOverlay(void* self) {
    u32 value;

    value = Field<u32>(self, 0x58);
    if (value < 0x14U) {
        Field<u32>(self, 0x58) = (u32)(value + 1);
    } else {
        Field<u32>(self, 0x58) = 0U;
        Field<bool>(self, 0x8F50) = Field<u8>(self, 0x8F50) == 0;
    }
    return 0;
}
}
