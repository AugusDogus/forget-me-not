#include "game/Field.h"

extern "C" {
void __destroy_new_array(void*, void (*)(void*, s16));
void __dla__FPv(void*);
void DestroyCropActor(void*, s16);
void ResetCropDisplayPlants(void*);
void ReleaseCropModels(void*);
void ShutdownRareEffectManager(s32);
void ReleaseFarmWorkPool(void*);
#ifdef AWL_HOST
void ReleaseNativeCropField(void*);
#endif

void ReleaseCropField(u8* self) {
#ifdef AWL_HOST
    ReleaseNativeCropField(self);
#else
    u8* value;
    u8 value2;

    ResetCropDisplayPlants(self);
    value2 = 0;
    if ((Field<u8*>(self, 0x48) != NULL) && (Field<u8*>(self, 0x4C) != NULL)) {
        value2 = 1;
    }
    if (value2 != 0) {
        ReleaseCropModels(self + 0x1B0);
        ReleaseFarmWorkPool(self + 0x408);
        ShutdownRareEffectManager(Field<s32>(self, 0x45C));
        value = Field<u8*>(self, 0x48);
        if (value != NULL) {
            __dla__FPv(value - 0x10);
        }
        Field<u8*>(self, 0x48) = NULL;
        __destroy_new_array(Field<u8*>(self, 0x4C), &DestroyCropActor);
        Field<u8*>(self, 0x4C) = NULL;
    }
#endif
}
}
