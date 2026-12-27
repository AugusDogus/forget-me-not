#ifdef AWL_HOST
#include "game/RucksackWindow.h"

extern "C" s32 GetRucksackStaminaMotion(RucksackMenu* menu) {
    return menu->GetStaminaMotion();
}
#else
#include "game/Field.h"

extern "C" {
s32 GetStaminaEffectPercent(s32);

s32 GetRucksackStaminaMotion(void* self) {
    u32 value;

    value = GetStaminaEffectPercent(Field<s32>(self, 0x5480));
    if (value <= 0x14U) {
        return 0x14;
    }
    if (value <= 0x28U) {
        return 0x16;
    }
    return 0;
}
}
#endif
