#include "game/CropItem.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Task.h"
#include "game/states/ObjectFarm.h"

struct FarmPlot {
    u8 prefix[4];
    s16 seed;
    s8 stage;
    s8 state;
    u8 data[0x24 - 8];
    PriorityMask flags;
};

struct FarmRequest : StateEvent {
    s32 amount;
    s32 item;
};

struct FarmGrid;
struct CropDisplay;

struct CropMethods {
    void (CropDisplay::*setCrop)(const CropItem&);
    void (CropDisplay::*setStage)(s32);
    void (CropDisplay::*setState)(s32);
};

extern "C" {
extern void* gSaveGame;
extern const u32 lbl_8024FAAC[4];
extern const u32 lbl_8024FABC[4];
FarmPlot* GetSavedCropRecord(void*, s32);
ObjectFarm* BeginFarmAction(ObjectFarm*, s8);
void ClearFarmAction(ObjectFarm*);
bool HasAdjacentTree(FarmGrid*, s32);
bool TrySetCropSeed(FarmPlot*, s16);
void RefillCropWater(FarmPlot*);
u32 ConsumeCropWater(FarmPlot*, u32);
s32 SetCropPlotState(FarmPlot*, s32);
s32 SetPreviousCropPlotState(FarmPlot*, s32);
void AddCropFertilizer(FarmPlot*, u32);
u32 ConsumeCropFertilizer(FarmPlot*, u32);
bool IsCropFertilizerFull(FarmPlot*);
s32 GetCropFertilizerLevel(FarmPlot*);
void AddCropStageProgress(FarmPlot*, u32);
bool RollCropStageAdvance(FarmPlot*);
void AddCropFertilizerProgress(FarmPlot*, u32);
bool RollCropQualityUpgrade(FarmPlot*);
void ResetCropFertilizerProgress(FarmPlot*);
void StartCropCrowdingTimer(FarmPlot*);
bool IsCropCrowded(FarmPlot*);
void StartUnsuitableCropTimer(FarmPlot*);
void AdvanceUnsuitableCropTimer(FarmPlot*);
void AdvanceCropCrowdingTimer(FarmPlot*);
void AddCropDryness(FarmPlot*, u32);
void ResetCropDryness(FarmPlot*);
bool IsCropWilting(FarmPlot*);
bool RollCropCrowdingExpiry(FarmPlot*);
bool HasUnsuitableCropConditions(FarmPlot*);
bool RollUnsuitableCropExpiry(FarmPlot*);
bool HasCropDriedOut(FarmPlot*);
}

static inline FarmPlot* Plot(const ObjectFarm* self) {
    return GetSavedCropRecord(gSaveGame, self->index);
}

static inline void ChangeState(ObjectFarm* self, s32 next) {
    s32 current = Plot(self)->state;
    SetPreviousCropPlotState(Plot(self), current);
    s32 state = SetCropPlotState(Plot(self), next);
    (self->*objectFarmTable[state].callbacks[0])(NULL);
}

static inline s32 FinishAction(ObjectFarm* self) {
    ClearFarmAction(self);
    FarmPlot* plot = Plot(self);
    plot->flags[0].value = 0;
    // Reading the bit again also invokes the packed value write-back.
    plot->flags[0];
    ChangeState(self, 2);
    return 1;
}

s32 ObjectFarm::FinishFarmHoeAction(StateEvent*) {
    return FinishAction(this);
}

s32 ObjectFarm::FinishFarmSickleAction(StateEvent*) {
    return FinishAction(this);
}

extern "C" s32 HandleCommonFarmRequest(ObjectFarm* self, const FarmRequest* event) {
    switch (event->kind) {
    case 1: {
        FarmPlot* plot = Plot(self);
        switch (itemTable[event->item].category) {
        case 3:
            BeginFarmAction(self, 1);
            Field<PriorityMask>(self, 0x8C)[3].value = event->amount > 0;
            return 0;
        case 16:
            if (!IsCropFertilizerFull(plot)) {
                BeginFarmAction(self, 2);
                AddCropFertilizer(plot, 9000);
                return 0;
            }
            return 2;
        }
        break;
    }
    case 10:
        BeginFarmAction(self, 7);
        return 0;
    case 45:
        Field<PriorityMask>(self, 0x8C)[2].Set();
        ClearFarmAction(self);
        return 0;
    case 51:
        ClearFarmAction(self);
        RefillCropWater(Plot(self));
        return 0;
    default:
        ClearFarmAction(self);
        break;
    }
    return 3;
}

extern "C" void CheckCropTreeCrowding(ObjectFarm* self) {
    if (HasAdjacentTree(Field<FarmGrid*>(self, 0x70), self->field75)) {
        StartCropCrowdingTimer(Plot(self));
        CropDisplay& display = Field<CropDisplay>(self, 0xAC);
        (display.*Field<CropMethods*>(self, 0x170)->setState)(3);
    }
}

static inline u32 SeasonalAmount(const GameTime* clock) {
    return lbl_8024FABC[clock->Hour() % 4] * (lbl_8024FAAC[clock->Season() % 4] * 15) / 100;
}

extern "C" void AdvanceCropGrowthAtSeasonalRate(ObjectFarm* self) {
    u32 amount = SeasonalAmount(GameClock::Instance());
    FarmPlot* plot = Plot(self);
    ConsumeCropWater(plot, amount);
    AddCropStageProgress(plot, amount);
}

static inline bool HideCrop(s32 state) {
    return state == 3 || state == 12 || state == 19;
}

extern "C" void TryImproveCropQuality(ObjectFarm* self) {
    FarmPlot* plot = Plot(self);
    if (RollCropQualityUpgrade(plot)) {
        CropItem item(plot->seed);
        item.Improve();
        TrySetCropSeed(plot, item.SeedId());
        if (!HideCrop(Plot(self)->state)) {
            CropDisplay& display = Field<CropDisplay>(self, 0xAC);
            (display.*Field<CropMethods*>(self, 0x170)->setCrop)(item);
        }
        ResetCropFertilizerProgress(plot);
    }
}

extern "C" void TryAdvanceLateCropState(ObjectFarm* self, u32 events, s32 next) {
    if ((events & 0x30) && RollCropStageAdvance(Plot(self))) {
        ChangeState(self, next);
    }
}

extern "C" void TryAdvanceYoungTreeState(ObjectFarm* self, u32 events, s32 next) {
    if ((events & 0x30) && RollCropStageAdvance(Plot(self))) {
        ChangeState(self, next);
    }
}

extern "C" void UpdateCropGrowthAndSoil(ObjectFarm* self, u32 events) {
    if (events & 4) {
        AdvanceCropGrowthAtSeasonalRate(self);
        FarmPlot* plot = Plot(self);
        AddCropFertilizerProgress(plot, ConsumeCropFertilizer(plot, 15));
        reinterpret_cast<u8*>(self)[0x236] = GetCropFertilizerLevel(plot);
    }
}

extern "C" void UpdateTreeGrowthAndQuality(ObjectFarm* self, u32 events) {
    if (events & 0x30) {
        TryImproveCropQuality(self);
    }
    UpdateCropGrowthAndSoil(self, events);
}

extern "C" bool IsTreeCrowdingNeighbor(ObjectFarm* self) {
    s32 state = Plot(self)->state;
    if (state == 22) {
        return true;
    }
    if (state == 23) {
        return true;
    }
    if (state == 24) {
        return true;
    }
    if (state == 21 && !IsCropCrowded(Plot(self))) {
        return true;
    }
    return false;
}

extern "C" void TryAdvanceEarlyCropState(ObjectFarm* self, u32 events, s32 next) {
    FarmPlot* plot = Plot(self);
    if ((events & 0x10) && RollUnsuitableCropExpiry(plot)) {
        ChangeState(self, 2);
        return;
    }
    if (events & 0x30) {
        if (HasCropDriedOut(plot)) {
            ChangeState(self, 2);
        } else if (RollCropStageAdvance(plot)) {
            ChangeState(self, next);
        }
    }
}

extern "C" void TryAdvanceMidCropState(ObjectFarm* self, u32 events, s32 next, s32 fallback) {
    FarmPlot* plot = Plot(self);
    if ((events & 0x10) && RollUnsuitableCropExpiry(plot)) {
        ChangeState(self, fallback);
        return;
    }
    if (events & 0x30) {
        if (RollCropCrowdingExpiry(plot)) {
            ChangeState(self, fallback);
        } else if (HasCropDriedOut(plot)) {
            ChangeState(self, fallback);
        } else if (RollCropStageAdvance(plot) && !IsCropCrowded(plot) && !HasUnsuitableCropConditions(plot)) {
            ChangeState(self, next);
        }
    }
}

static inline void SetCropState(ObjectFarm* self, s32 state) {
    CropDisplay& display = Field<CropDisplay>(self, 0xAC);
    (display.*Field<CropMethods*>(self, 0x170)->setState)(state);
}

static inline void CheckSeason(ObjectFarm* self) {
    s32 seed;
    FarmPlot* plot = GetSavedCropRecord(gSaveGame, self->index);
    seed = plot->seed;
    if (!CropItem(seed).GrowsIn(GameClock::Instance()->Season())) {
        StartUnsuitableCropTimer(plot);
        SetCropState(self, 3);
    }
}

static inline void UpdateGrowth(ObjectFarm* self) {
    FarmPlot* plot = Plot(self);
    u32 amount = SeasonalAmount(GameClock::Instance());
    u32 applied = ConsumeCropWater(plot, amount);
    if (applied) {
        AddCropStageProgress(plot, applied);
        if (IsCropWilting(plot)) {
            SetCropState(self, 0);
        }
        ResetCropDryness(plot);
    } else {
        AddCropStageProgress(plot, amount * 70 / 100);
        AddCropDryness(plot, amount);
        if (IsCropWilting(plot) && !Field<s8>(self, 0xBD)) {
            SetCropState(self, 2);
        }
    }
}

static inline void UpdateSoil(ObjectFarm* self) {
    FarmPlot* soil = Plot(self);
    AddCropFertilizerProgress(soil, ConsumeCropFertilizer(soil, 15));
    reinterpret_cast<u8*>(self)[0x236] = GetCropFertilizerLevel(soil);
}

extern "C" void UpdateEarlyCropGrowth(ObjectFarm* self, u32 events) {
    if (events & 0x10) {
        CheckSeason(self);
    }
    if (events & 0x30) {
        TryImproveCropQuality(self);
    }
    if (events & 4) {
        AdvanceUnsuitableCropTimer(Plot(self));
        UpdateGrowth(self);
        UpdateSoil(self);
    }
}

extern "C" void UpdateMidCropGrowth(ObjectFarm* self, u32 events) {
    if (events & 0x10) {
        CheckSeason(self);
    }
    if (events & 0x30) {
        TryImproveCropQuality(self);
    }
    if (events & 4) {
        FarmPlot* current = Plot(self);
        AdvanceUnsuitableCropTimer(current);
        AdvanceCropCrowdingTimer(current);
        UpdateGrowth(self);
        UpdateSoil(self);
    }
}
