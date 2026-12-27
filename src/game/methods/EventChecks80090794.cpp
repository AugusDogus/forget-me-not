#include "game/CropItem.h"
#include "game/CropSave.h"
#include "game/states/ObjectFarm.h"

extern "C" {
CropSave* GetSavedCropRecord(void*, s32);
CropItem* ConstructCropItem(void*, s32);
bool IsCropItemEmpty(const CropItem*);
bool TrySetCropSeed(CropSave*, s32);
extern void* gSaveGame;

bool SetFarmPlotSeed(ObjectFarm* plot, s32 seed) {
#ifdef AWL_HOST
    return TrySetCropSeed(plot->Save(), seed);
#else
    u32 storage[sizeof(CropItem) / sizeof(u32)];
    TrySetCropSeed(GetSavedCropRecord(gSaveGame, plot->index), seed);
    return !IsCropItemEmpty(ConstructCropItem(storage, seed));
#endif
}
}
