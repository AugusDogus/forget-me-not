#include "game/Field.h"

extern "C" u32 ConsumeCropWater(void* self, u32 requested) {
    u32 amount = Field<u16>(self, 0xA);
    if (amount > requested) {
        amount = requested;
    }
    Field<u16>(self, 0xA) -= amount;
    return amount;
}

extern "C" s32 GetCropMoistureLevel(const void* self) {
    u32 amount = Field<u16>(self, 0xA);
    if (amount < 2250) {
        return 0;
    }
    if (amount < 4500) {
        return 1;
    }
    s32 level = 3;
    if (amount < 6750) {
        level = 2;
    }
    return level;
}

extern "C" u32 ConsumeCropFertilizer(void* self, u32 requested) {
    u32 amount = Field<u16>(self, 0xC);
    if (amount > requested) {
        amount = requested;
    }
    Field<u16>(self, 0xC) -= amount;
    return amount;
}
