#include "game/CropSave.h"
#include "game/states/ObjectFarm.h"

typedef ObjectFarm Owner;

FarmState objectFarmTable[] = {
    { // State 0
        {&Owner::EnterInactiveFarmPlot, &Owner::fn_80095EAC, &Owner::fn_800964EC, &Owner::fn_80096994},
        {
            {{&Owner::fn_80096EF0, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
        },
    },
    { // State 1
        {&Owner::EnterUntilledPlot, &Owner::fn_80095EB0, &Owner::UpdateUntilledPlotSoil, &Owner::DispatchUntilledPlotEvents},
        {
            {{&Owner::HandleUntilledPlotRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 2
        {&Owner::EnterTilledPlot, &Owner::TryExpireTilledPlot, &Owner::UpdateTilledPlotSoil, &Owner::DispatchTilledPlotEvents},
        {
            {{&Owner::HandleTilledPlotRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishCropPlanting}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 3
        {&Owner::EnterFoliageCropSeedStage, &Owner::TrySproutFoliageCrop, &Owner::UpdateFoliageCropSeedGrowth, &Owner::DispatchFoliageCropSeedEvents},
        {
            {{&Owner::HandleFoliageCropSeedRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 4
        {&Owner::EnterFoliageCropSproutStage, &Owner::TryAdvanceFoliageCropSprout, &Owner::UpdateFoliageCropSproutGrowth, &Owner::DispatchFoliageCropSproutEvents},
        {
            {{&Owner::HandleFoliageCropSproutRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 5
        {&Owner::EnterFoliageCropGrowthStage2, &Owner::TryAdvanceFoliageCropGrowthStage2, &Owner::UpdateFoliageCropGrowthStage2, &Owner::DispatchFoliageCropGrowthStage2Events},
        {
            {{&Owner::HandleFoliageCropGrowthStage2Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 6
        {&Owner::EnterFoliageCropGrowthStage3, &Owner::TryAdvanceFoliageCropGrowthStage3, &Owner::UpdateFoliageCropGrowthStage3, &Owner::DispatchFoliageCropGrowthStage3Events},
        {
            {{&Owner::HandleFoliageCropGrowthStage3Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 7
        {&Owner::EnterFoliageCropGrowthStage4, &Owner::TryAdvanceFoliageCropGrowthStage4, &Owner::UpdateFoliageCropGrowthStage4, &Owner::DispatchFoliageCropGrowthStage4Events},
        {
            {{&Owner::HandleFoliageCropGrowthStage4Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 8
        {&Owner::EnterUnripeFoliageCrop, &Owner::TryRipenFoliageCrop, &Owner::UpdateUnripeFoliageCropGrowth, &Owner::DispatchUnripeFoliageCropEvents},
        {
            {{&Owner::HandleUnripeFoliageCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 9
        {&Owner::EnterRipeFoliageCrop, &Owner::TryAdvanceRipeFoliageCrop, &Owner::UpdateRipeFoliageCropGrowth, &Owner::DispatchRipeFoliageCropEvents},
        {
            {{&Owner::HandleRipeFoliageCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropHarvest}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 10
        {&Owner::EnterLateFoliageCropStage, &Owner::TryAdvanceLateFoliageCrop, &Owner::UpdateLateFoliageCropGrowth, &Owner::DispatchLateFoliageCropEvents},
        {
            {{&Owner::HandleLateFoliageCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFoliageCropHarvest}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 11
        {&Owner::EnterFinalFoliageCropStage, &Owner::TryExpireFoliageCrop, &Owner::UpdateFinalFoliageCropGrowth, &Owner::DispatchFinalFoliageCropEvents},
        {
            {{&Owner::HandleFinalFoliageCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 12
        {&Owner::EnterRootCropSeedStage, &Owner::TrySproutRootCrop, &Owner::UpdateRootCropSeedGrowth, &Owner::DispatchRootCropSeedEvents},
        {
            {{&Owner::HandleRootCropSeedRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 13
        {&Owner::EnterRootCropSproutStage, &Owner::TryAdvanceRootCropSprout, &Owner::UpdateRootCropSproutGrowth, &Owner::DispatchRootCropSproutEvents},
        {
            {{&Owner::HandleRootCropSproutRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 14
        {&Owner::EnterRootCropGrowthStage2, &Owner::TryAdvanceRootCropGrowthStage2, &Owner::UpdateRootCropGrowthStage2, &Owner::DispatchRootCropGrowthStage2Events},
        {
            {{&Owner::HandleRootCropGrowthStage2Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 15
        {&Owner::EnterRootCropGrowthStage3, &Owner::TryAdvanceRootCropGrowthStage3, &Owner::UpdateRootCropGrowthStage3, &Owner::DispatchRootCropGrowthStage3Events},
        {
            {{&Owner::HandleRootCropGrowthStage3Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 16
        {&Owner::EnterRootCropGrowthStage4, &Owner::TryAdvanceRootCropGrowthStage4, &Owner::UpdateRootCropGrowthStage4, &Owner::DispatchRootCropGrowthStage4Events},
        {
            {{&Owner::HandleRootCropGrowthStage4Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 17
        {&Owner::EnterRipeRootCrop, &Owner::TryAdvanceRipeRootCrop, &Owner::UpdateRipeRootCropGrowth, &Owner::DispatchRipeRootCropEvents},
        {
            {{&Owner::HandleRipeRootCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropHarvest}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 18
        {&Owner::EnterFinalRootCropStage, &Owner::TryExpireRootCrop, &Owner::UpdateFinalRootCropGrowth, &Owner::DispatchFinalRootCropEvents},
        {
            {{&Owner::HandleFinalRootCropRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropHarvest}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 19
        {&Owner::EnterTreeSeedStage, &Owner::TrySproutTreeSeed, &Owner::UpdateTreeSeedGrowth, &Owner::DispatchTreeSeedEvents},
        {
            {{&Owner::HandleTreeSeedRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishRootCropHarvest}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 20
        {&Owner::EnterTreeSproutStage, &Owner::TryAdvanceTreeSprout, &Owner::UpdateTreeSproutGrowth, &Owner::DispatchTreeSproutEvents},
        {
            {{&Owner::HandleTreeSproutRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 21
        {&Owner::EnterTreeGrowthStage2, &Owner::TryAdvanceTreeGrowthStage2, &Owner::UpdateTreeGrowthStage2, &Owner::DispatchTreeGrowthStage2Events},
        {
            {{&Owner::HandleTreeGrowthStage2Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmHoeAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSickleAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 22
        {&Owner::EnterTreeGrowthStage3, &Owner::TryFinishTreeGrowth, &Owner::UpdateTreeGrowthStage3, &Owner::DispatchTreeGrowthStage3Events},
        {
            {{&Owner::HandleTreeGrowthStage3Request, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeHoeAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeSickleAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 23
        {&Owner::EnterOutOfSeasonTree, &Owner::TryStartTreeFruitSeason, &Owner::UpdateOutOfSeasonTreeQuality, &Owner::DispatchOutOfSeasonTreeEvents},
        {
            {{&Owner::HandleOutOfSeasonTreeRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeHoeAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeSickleAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::HandleTreeShakeAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
    { // State 24
        {&Owner::EnterFruitingTree, &Owner::UpdateFruitingTreeSeason, &Owner::UpdateFruitingTreeLayersAndAge, &Owner::DispatchFruitingTreeEvents},
        {
            {{&Owner::HandleFruitingTreeRequest, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishCropWatering, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::FinishFarmSoilTreatment}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeHoeAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::FinishTreeSickleAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::HandleTreeShakeAction, &Owner::IgnoreFarmAction}},
            {{&Owner::IgnoreFarmAction, &Owner::DispatchFarmActionCompletion, &Owner::TryOpenCropInspection}},
        },
    },
};

CropSave::~CropSave() {}

CropSave::CropSave()
    : seed(0), stage(-1), field07(0), field08(0), water(0), fertilizer(0), stageProgress(0),
      growth(0), progress7(0), timer8(0), timer9(0), tick(0), field21(0) {
    flags.Clear();
    previous.Clear();
}

struct CropFlagSnapshot : CropSaveFlags {
    explicit CropFlagSnapshot(const CropSaveFlags& source) : CropSaveFlags(source) {}
};

extern "C" CropFlagSnapshot GetTreeLayerSnapshot(const CropSave* self) {
    return CropFlagSnapshot(self->previous);
}

struct CropPairs : PackedArray {
    CropPairs(u8* storage) : PackedArray(2, 8, storage, 0) {}
};

struct CropPairStorage : CropPairs {
    CropPairStorage() : CropPairs(storage) {
        Clear();
    }

    u8 storage[8];
};

struct CropPattern : CropPairStorage {
    CropPattern();
};

extern "C" {
CropSave* GetCropActorSave(ObjectFarm*);
void ClearFarmAction(ObjectFarm*);
void FillCropFruitMask(CropPattern*, u32);
}

inline CropPattern::CropPattern() {
    FillCropFruitMask(this, 0);
}

s32 ObjectFarm::FinishFoliageCropHarvest(StateEvent*) {
    ClearFarmAction(this);
    {
        CropPattern pattern;
#ifdef AWL_HOST
        (visual.*visual.handlers->setFruit)(pattern);
#else
        (visual.*callbacks->apply)(&pattern);
#endif
    }
    GetCropActorSave(this)->Assign(2, false);
    return 1;
}
