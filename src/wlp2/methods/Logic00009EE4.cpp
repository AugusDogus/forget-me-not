#include "game/CropItem.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#endif

extern "C" {
#ifdef AWL_HOST
s16 GetCropSeedId(const CropItem*);
bool HasRecordedCropSpecies(CropLedger*, s32);

void ClassifyHybridCropResult(Hybrid::Plant*, Hybrid::Result* result) {
    CropLedger* records = &gSaveGame->cropLedger;
    s32 item = result->item;
    s32& type = result->type;
    if (item == NoItem) {
        type = 7;
        return;
    }

    CropItem crop(item);
    s32 seed = GetCropSeedId(&crop);
    crop.Set(seed);
    switch (crop.record->generation) {
    case 1:
        if (!HasRecordedCropSpecies(records, item)) {
            type = 1;
        } else {
            type = 3;
        }
        break;
    case 2:
        if (!HasRecordedCropSpecies(records, item)) {
            type = 0;
        } else {
            type = 3;
        }
        break;
    case 0:
    default:
        if (CropItem::Traits(seed) != NormalSeed) {
            type = 4;
        } else {
            type = 2;
        }
        break;
    }
}
#else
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
#endif
}
