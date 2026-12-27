#include "game/Field.h"

extern "C" {
f32 GetChildMotionTimerScale(void* self) {
    return 0.25f + (1.5f * (f32)(Field<u8>(self, 7) / 100U));
}
}
