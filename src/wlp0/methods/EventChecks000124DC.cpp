#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"
extern "C" s32 BlinkBoardPauseOverlay(BoardPlay* self) {
    if (self->timer < 20) {
        ++self->timer;
    } else {
        self->timer = 0;
        self->overlay.enabled = !self->overlay.enabled;
    }
    return 0;
}
#else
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
#endif
