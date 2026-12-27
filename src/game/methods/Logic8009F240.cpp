#include "game/CropItem.h"
#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/Random.h"

extern "C" {
extern s32 lbl_80346F08;
extern s32 lbl_80346F0C;
// This caller uses the sign-extended result of CropItem::Fertilizer.
s32 GetCropFertilizerRequirement(const CropItem&);

bool RollCropQualityUpgrade(const void* self) {
    if (Field<PackedArray>(self, 0x24).Get(6)) {
        s32 minimum;
        s32 base = GetCropFertilizerRequirement(CropItem(Field<s16>(self, 4))) * 9000;
        minimum = lbl_80346F08;
        s32 factor = minimum + NextRandom() % (lbl_80346F0C - minimum + 1);
        u32 amount = Field<u32>(self, 0x14);
        return amount >= static_cast<u32>(base * factor / 1000);
    }
    return false;
}
}
