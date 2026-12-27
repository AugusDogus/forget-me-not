#include "dolphin/types.h"

s32 GetCropFertilizerLevel(void* self) {
    u16 value;

    value = (*(u16*)((u8*)(self) + 0xC));
    if (value > 0x1770U) {
        return 3;
    }
    if (value > 0xBB8U) {
        return 2;
    }
    return value != 0;
}
