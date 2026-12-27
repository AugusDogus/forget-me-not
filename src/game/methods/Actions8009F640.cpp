#include "game/CropSave.h"

extern "C" {
u32 GetPackedArrayValue(const PackedArray*, u32);

u8 IsCropCrowded(const CropSave* crop) {
    return GetPackedArrayValue(&crop->flags, 8) != 0;
}

u8 HasUnsuitableCropConditions(const CropSave* crop) {
    return GetPackedArrayValue(&crop->flags, 9) != 0;
}

CropSlot* SetTreeFruitStage(CropSlot* slot, s8 stage) {
    slot->type = stage;
    slot->age = 0;
    return slot;
}
}
