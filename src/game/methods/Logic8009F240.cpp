#include "game/CropItem.h"
#include "game/CropSave.h"
#include "game/PackedArray.h"
#include "game/Random.h"

extern "C" {
extern s32 lbl_80346F08;
extern s32 lbl_80346F0C;
// This caller uses the sign-extended result of CropItem::Fertilizer.
CropItemShort GetCropFertilizerRequirement(const CropItem&);

bool RollCropQualityUpgrade(const CropSave* self) {
    if (self->flags.Get(6)) {
        s32 minimum;
        s32 base = GetCropFertilizerRequirement(CropItem(self->seed)) * 9000;
        minimum = lbl_80346F08;
        s32 factor = minimum + NextRandom() % (lbl_80346F0C - minimum + 1);
        u32 amount = self->growth;
        return amount >= static_cast<u32>(base * factor / 1000);
    }
    return false;
}
}
