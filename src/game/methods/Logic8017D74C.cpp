#include "game/Field.h"

extern "C" {
void SetMotionBlendRate(void*, f32);

void SetMotionSequenceSpeed(u8* self, f32 speed) {
    Field<f32>(self, 8) = speed;
    u32 flags = Field<const u32*>(self, 0)[0];
    if ((flags >> 12) & 1) {
        f32 rate = flags & 0x01000000 ? -1.0f : 1.0f;
        rate *= speed;
        SetMotionBlendRate(self + 0x40, rate);
        u32 secondary = (Field<const u32*>(self, 0)[1] >> 11) & 0x7F;
        s32 index = secondary == 0x7F ? -1 : static_cast<s32>(secondary);
        if (index >= 0) {
            SetMotionBlendRate(self + 0x80, rate);
        }
    }
}
}
