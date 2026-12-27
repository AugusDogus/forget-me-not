#include "game/Field.h"
#ifdef AWL_HOST
#include "game/CropSave.h"
#endif

#ifdef AWL_HOST
extern "C" u32 ConsumeCropWater(CropSave* self, u32 requested) {
    u32 amount = self->water;
#else
extern "C" u32 ConsumeCropWater(void* self, u32 requested) {
    u32 amount = Field<u16>(self, 0xA);
#endif
    if (amount > requested) {
        amount = requested;
    }
#ifdef AWL_HOST
    self->water -= amount;
#else
    Field<u16>(self, 0xA) -= amount;
#endif
    return amount;
}

#ifdef AWL_HOST
extern "C" s32 GetCropMoistureLevel(const CropSave* self) {
    u32 amount = self->water;
#else
extern "C" s32 GetCropMoistureLevel(const void* self) {
    u32 amount = Field<u16>(self, 0xA);
#endif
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

#ifdef AWL_HOST
extern "C" u32 ConsumeCropFertilizer(CropSave* self, u32 requested) {
    u32 amount = self->fertilizer;
#else
extern "C" u32 ConsumeCropFertilizer(void* self, u32 requested) {
    u32 amount = Field<u16>(self, 0xC);
#endif
    if (amount > requested) {
        amount = requested;
    }
#ifdef AWL_HOST
    self->fertilizer -= amount;
#else
    Field<u16>(self, 0xC) -= amount;
#endif
    return amount;
}

#ifdef AWL_HOST
extern "C" u16 GetCropFertilizer(const CropSave* self) {
    return self->fertilizer;
}
#endif
