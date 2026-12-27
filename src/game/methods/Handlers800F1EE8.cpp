#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
s32 PlayPreviewCharacterMotion(void*, s32, f32);
s32 PlayCriticalStaminaPreviewMotion(void*, f32);
s32 PlayLowStaminaPreviewMotion(void*, f32);

void PlayRucksackStaminaMotion(u8* self) {
    s32 value;

    value = reinterpret_cast<Method0<0x10, 0x58, s32>*>(self)->Invoke();
    switch (value) {
    case 20:
        PlayCriticalStaminaPreviewMotion(self + 0x53AC, 0.5f);
        return;
    case 22:
        PlayLowStaminaPreviewMotion(self + 0x53AC, 0.5f);
        return;
    default:
    case 0:
        PlayPreviewCharacterMotion(self + 0x53AC, value, 0.5f);
        return;
    }
}
}
