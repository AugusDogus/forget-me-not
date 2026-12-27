#include "game/Field.h"

extern "C" {
void __destroy_new_array(s32, void*);
void __dla__FPv(s32);
void DestroyCropActor();
void ResetCropDisplayPlants(void*);
void ReleaseCropModels(void*);
void ShutdownRareEffectManager(s32);
void ReleaseFarmWorkPool(void*);

void ReleaseCropField(u8* self) {
    u32 value;
    u8 value2;

    ResetCropDisplayPlants(self);
    value2 = 0;
    if ((Field<u32>(self, 0x48) != 0U) && (Field<u32>(self, 0x4C) != 0U)) {
        value2 = 1;
    }
    if (value2 != 0) {
        ReleaseCropModels(self + 0x1B0);
        ReleaseFarmWorkPool(self + 0x408);
        ShutdownRareEffectManager(Field<s32>(self, 0x45C));
        value = Field<u32>(self, 0x48);
        if (value != 0U) {
            __dla__FPv(value - 0x10);
        }
        Field<u32>(self, 0x48) = 0U;
        __destroy_new_array(Field<u32>(self, 0x4C), &DestroyCropActor);
        Field<u32>(self, 0x4C) = 0U;
    }
}
}
