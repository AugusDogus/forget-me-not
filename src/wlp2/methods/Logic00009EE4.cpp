#include "game/CropItem.h"
#include "game/Field.h"

extern "C" {
// SeedId returns the sign-extended halfword in r3.
s32 GetCropSeedId(const CropItem*);
bool HasRecordedCropSpecies(void*, s32);
extern u8* gSaveGame;

void ClassifyHybridCropResult(void*, void* result) {
    void* records = gSaveGame + 0x14B50;
    s32 item = Field<s32>(result, 0x14);
    if (item == NoItem) {
        Field<s32>(result, 0x18) = 7;
        return;
    }

    CropItem crop(item);
    s32 seed = GetCropSeedId(&crop);
    crop.Set(seed);
    switch (crop.record->generation) {
    case 1:
        if (!HasRecordedCropSpecies(records, Field<s32>(result, 0x14))) {
            Field<s32>(result, 0x18) = 1;
        } else {
            Field<s32>(result, 0x18) = 3;
        }
        break;
    case 2:
        if (!HasRecordedCropSpecies(records, Field<s32>(result, 0x14))) {
            Field<s32>(result, 0x18) = 0;
        } else {
            Field<s32>(result, 0x18) = 3;
        }
        break;
    case 0:
    default:
        if (CropItem::Traits(seed) != NormalSeed) {
            Field<s32>(result, 0x18) = 4;
        } else {
            Field<s32>(result, 0x18) = 2;
        }
        break;
    }
}
}
