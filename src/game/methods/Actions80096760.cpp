#include "game/CropItem.h"
#include "game/CropSave.h"
#include "game/states/ObjectFarm.h"

extern "C" {
CropItem* ConstructCropItem(void* storage, s32 seed);
CropItemShort GetCropDrynessLimit(const CropItem&);
u32 GetPackedArrayValue(const PackedArray*, u32 index);
void ClearPackedArray(PackedArray*);
CropSave* GetCropActorSave(ObjectFarm*);
void AdvanceCropGrowthAtSeasonalRate(ObjectFarm*);
void ApplySoilFertilizer(ObjectFarm*);
void TryImproveCropQuality(ObjectFarm*);
void UpdateMidCropGrowth(ObjectFarm*, u32 events);
void UpdateCropGrowthAndSoil(ObjectFarm*, u32 events);
void UpdateTreeGrowthAndQuality(ObjectFarm*, u32 events);
void DispatchPendingFarmEvents(ObjectFarm*);
void AdvanceCropCrowdingTimer(CropSave*);

void UpdateRootCropGrowthStage4(ObjectFarm* plot, u32 events) {
    UpdateMidCropGrowth(plot, events);
}

void UpdateRipeRootCropGrowth(ObjectFarm* plot, u32 events) {
    UpdateCropGrowthAndSoil(plot, events);
}

void UpdateFinalRootCropGrowth(ObjectFarm* plot, u32 events) {
    UpdateCropGrowthAndSoil(plot, events);
}

void UpdateTreeSeedGrowth(ObjectFarm* plot, u32 events) {
    UpdateTreeGrowthAndQuality(plot, events);
}

void UpdateTreeSproutGrowth(ObjectFarm* plot, u32 events) {
    UpdateTreeGrowthAndQuality(plot, events);
}

void UpdateTreeGrowthStage2(ObjectFarm* plot, u32 events) {
    if (events & 0x30) {
        TryImproveCropQuality(plot);
    }
    if (events & 4) {
        AdvanceCropCrowdingTimer(GetCropActorSave(plot));
        AdvanceCropGrowthAtSeasonalRate(plot);
        ApplySoilFertilizer(plot);
    }
}

void UpdateTreeGrowthStage3(ObjectFarm* plot, u32 events) {
    UpdateTreeGrowthAndQuality(plot, events);
}

void UpdateOutOfSeasonTreeQuality(ObjectFarm* plot, u32 events) {
    if (events & 0x30) {
        TryImproveCropQuality(plot);
    }
    if (events & 4) {
        ApplySoilFertilizer(plot);
    }
}

void DispatchUntilledPlotEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchTilledPlotEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFoliageCropSeedEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFoliageCropSproutEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFoliageCropGrowthStage2Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFoliageCropGrowthStage3Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFoliageCropGrowthStage4Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchUnripeFoliageCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRipeFoliageCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchLateFoliageCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFinalFoliageCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRootCropSeedEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRootCropSproutEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRootCropGrowthStage2Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRootCropGrowthStage3Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRootCropGrowthStage4Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchRipeRootCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchFinalRootCropEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchTreeSeedEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchTreeSproutEvents(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchTreeGrowthStage2Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

void DispatchTreeGrowthStage3Events(ObjectFarm* plot) {
    DispatchPendingFarmEvents(plot);
}

CropSave* AddCropFertilizer(CropSave* plot, u32 amount) {
    plot->fertilizer += amount;
    if (plot->fertilizer > 9000U) {
        plot->fertilizer = 9000;
    }
    return plot;
}

bool IsCropFertilizerFull(const CropSave* plot) {
    return plot->fertilizer >= 9000U;
}

bool HasCropDriedOut(const CropSave* plot) {
#ifdef AWL_HOST
    if (plot->flags.Get(7)) {
        u32 limit = GetCropDrynessLimit(CropItem(plot->seed)) * 9000;
#else
    u32 itemStorage[sizeof(CropItem) / sizeof(u32)];
    if (GetPackedArrayValue(&plot->flags, 7)) {
        u32 limit = GetCropDrynessLimit(*ConstructCropItem(itemStorage, plot->seed)) * 9000;
#endif
        return plot->progress7 >= limit;
    }
    return false;
}

u8 SetTilledPlotDays(CropSave* plot, u8 days) {
    plot->field21 = days;
    if (plot->field21 > 10U) {
        plot->field21 = 10;
    }
    return plot->field21;
}

bool HasTilledPlotExpired(const CropSave* plot) {
    return plot->field21 >= 10U;
}

void ResetTreeLayerCycle(CropSave* tree) {
    tree->tick = 0;
    ClearPackedArray(&tree->previous);
}
}
