#include "game/Item.h"

extern "C" bool HasHighCropAppraisalRating(s32 index) {
    const ItemInfo& item = itemTable[index];
    s32 value = item.field18[2];
    return u8(4 <= value);
}

extern "C" bool HasLowCropAppraisalRating(s32 index) {
    const ItemInfo& item = itemTable[index];
    s32 value = item.field18[2];
    return u8(2 >= value);
}
