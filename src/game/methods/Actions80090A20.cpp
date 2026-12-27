#include "game/PackedArray.h"

struct ObjectFarm;
#ifdef AWL_HOST
struct CropSave;
typedef CropSave FarmPlot;
#else
struct FarmPlot;
#endif
struct CropTile;

struct CropGroup {
    s32 width, depth;
    u8 soil;
    CropTile* plots;
};

extern "C" {
FarmPlot* GetCropActorSave(ObjectFarm*);
u32 CalculateSoilWaterLoss();
s32 GetSoilFertilizerLoss();
void TryAdvanceEarlyCropState(ObjectFarm*, u32, s32);
void TryAdvanceMidCropState(ObjectFarm*, u32, s32, s32);
void TryAdvanceLateCropState(ObjectFarm*, u32, s32);
void TryAdvanceYoungTreeState(ObjectFarm*, u32, s32);
void UpdateEarlyCropGrowth(ObjectFarm*, u32);
void UpdateMidCropGrowth(ObjectFarm*, u32);
void UpdateCropGrowthAndSoil(ObjectFarm*, u32);
u32 ConsumeCropWater(FarmPlot*, u32);
u32 ConsumeCropFertilizer(FarmPlot*, u32);
#ifdef AWL_HOST
u8 GetTilledPlotDays(const FarmPlot*);
u8 SetTilledPlotDays(FarmPlot*, u8);
#else
s32 GetTilledPlotDays(const FarmPlot*);
u8 SetTilledPlotDays(FarmPlot*, s32);
#endif
u32 GetPackedArrayValue(const PackedArray*, u32);

CropGroup* ConstructCropGroup(CropGroup* group) {
    group->width = 0;
    group->depth = 0;
    group->soil = 0;
    group->plots = NULL;
    return group;
}

static inline bool HasVisiblePlots(const PackedArray* visibility, u32 count) {
    for (u32 index = 0; index < count; ++index) {
        if (GetPackedArrayValue(visibility, index)) {
            return true;
        }
    }
    return false;
}

bool HasVisibleSmallCropPlots(const PackedArray* visibility) {
    return HasVisiblePlots(visibility, 8);
}

bool HasVisibleCropRowPlots(const PackedArray* visibility) {
    return HasVisiblePlots(visibility, 36);
}

bool HasVisibleFarmTiles(const PackedArray* visibility) {
    return HasVisiblePlots(visibility, 210);
}

void TrySproutFoliageCrop(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 4);
}

void TryAdvanceFoliageCropSprout(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 5);
}

void TryAdvanceFoliageCropGrowthStage2(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 6);
}

void TryAdvanceFoliageCropGrowthStage3(ObjectFarm* self, u32 events) {
    TryAdvanceMidCropState(self, events, 7, 0xA);
}

void TryAdvanceFoliageCropGrowthStage4(ObjectFarm* self, u32 events) {
    TryAdvanceMidCropState(self, events, 8, 0xA);
}

void TryRipenFoliageCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 9);
}

void TryAdvanceRipeFoliageCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 0xA);
}

void TryAdvanceLateFoliageCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 0xB);
}

void TryExpireFoliageCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 2);
}

void TrySproutRootCrop(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 0xD);
}

void TryAdvanceRootCropSprout(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 0xE);
}

void TryAdvanceRootCropGrowthStage2(ObjectFarm* self, u32 events) {
    TryAdvanceEarlyCropState(self, events, 0xF);
}

void TryAdvanceRootCropGrowthStage3(ObjectFarm* self, u32 events) {
    TryAdvanceMidCropState(self, events, 0x10, 0x12);
}

void TryAdvanceRootCropGrowthStage4(ObjectFarm* self, u32 events) {
    TryAdvanceMidCropState(self, events, 0x11, 0x12);
}

void TryAdvanceRipeRootCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 0x12);
}

void TryExpireRootCrop(ObjectFarm* self, u32 events) {
    TryAdvanceLateCropState(self, events, 2);
}

void TrySproutTreeSeed(ObjectFarm* self, u32 events) {
    TryAdvanceYoungTreeState(self, events, 0x14);
}

void TryAdvanceTreeSprout(ObjectFarm* self, u32 events) {
    TryAdvanceYoungTreeState(self, events, 0x15);
}

void UpdateTilledPlotSoil(ObjectFarm* self, u32 events) {
    FarmPlot* soil = GetCropActorSave(self);
    if (events & 0x10) {
        SetTilledPlotDays(soil, GetTilledPlotDays(soil) + 1);
    }
    if (events & 4) {
        ConsumeCropWater(soil, CalculateSoilWaterLoss());
        ConsumeCropFertilizer(soil, GetSoilFertilizerLoss());
    }
}

void UpdateFoliageCropSeedGrowth(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateFoliageCropSproutGrowth(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateFoliageCropGrowthStage2(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateFoliageCropGrowthStage3(ObjectFarm* self, u32 events) {
    UpdateMidCropGrowth(self, events);
}

void UpdateFoliageCropGrowthStage4(ObjectFarm* self, u32 events) {
    UpdateMidCropGrowth(self, events);
}

void UpdateUnripeFoliageCropGrowth(ObjectFarm* self, u32 events) {
    UpdateCropGrowthAndSoil(self, events);
}

void UpdateRipeFoliageCropGrowth(ObjectFarm* self, u32 events) {
    UpdateCropGrowthAndSoil(self, events);
}

void UpdateLateFoliageCropGrowth(ObjectFarm* self, u32 events) {
    UpdateCropGrowthAndSoil(self, events);
}

void UpdateFinalFoliageCropGrowth(ObjectFarm* self, u32 events) {
    UpdateCropGrowthAndSoil(self, events);
}

void UpdateRootCropSeedGrowth(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateRootCropSproutGrowth(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateRootCropGrowthStage2(ObjectFarm* self, u32 events) {
    UpdateEarlyCropGrowth(self, events);
}

void UpdateRootCropGrowthStage3(ObjectFarm* self, u32 events) {
    UpdateMidCropGrowth(self, events);
}
}
