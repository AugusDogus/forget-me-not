#ifndef GAME_STATES_OBJECTFARM_H
#define GAME_STATES_OBJECTFARM_H

#include "dolphin/mtx.h"
#include "game/State.h"
#include "game/Task.h"

struct CropPosition {
    Vec point;
};

struct CropPayload {
    CropPosition position;
    u32 level;
};

struct CropPattern;

#ifdef AWL_HOST
#include "game/CropGraphic.h"
#include "game/CropSave.h"
#include "game/MapObject.h"
#include "game/PlotActor.h"
#include "game/RareEffect.h"

struct ObjectFarm;

struct FarmRequest : StateEvent {
    uaddr data;
    s32 item;
};

struct CropGroup {
    s32 width, depth;
    u8 soil;
    ObjectFarm* plots;

    ObjectFarm* Cell(s32 row, s32 column);
    s32 CellId(s32 row, s32 column);
};

typedef CropGraphic CropVisual;

// The controller, growth handlers and display all operate on the same actor.
struct CropActor : PlotActor {
    CropActor();
    virtual ~CropActor();
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);

    CropGroup* plot;
    u8 index;
    u8 field75;
    s8 phase;
    s8 action;
    u8 result;
    u8 hits;
    CropPayload payload;
    PriorityMask flags;
    RareEffect* effect;
    CropGraphic visual;
    PlotGraphic ground;
    MapObject collision;
    u32 cell;

    CropSave* Save() const;
    s32 State() const;
    bool IsReady() const;
    void Activate() {
        ground.state = 2;
        collision.enabled = true;
    }
};

struct ObjectFarm : CropActor {
#else
struct CropVisual {
    u8 data[0xC4];
};

struct CropCallbacks {
    u8 data[0x3C];
    void (CropVisual::*apply)(CropPattern*);
};

struct ObjectFarm {
    u8 data[0x4C];
    Vec position;
    Vec direction;
    u8 field64[0x10];
    u8 index;
    u8 field75;
    s8 phase;
    s8 action;
    u8 result;
    u8 hits;
    u8 field7A[2];
    CropPayload payload;
    PriorityMask flags;
    u8 fieldA8[4];
    CropVisual visual;
    CropCallbacks* callbacks;
#endif

    s32 EnterInactiveFarmPlot(StateEvent*);
    s32 fn_80095EAC(StateEvent*);
    s32 fn_800964EC(StateEvent*);
    s32 fn_80096994(StateEvent*);
    s32 fn_80096EF0(StateEvent*);
    s32 IgnoreFarmAction(StateEvent*);
    s32 EnterUntilledPlot(StateEvent*);
    s32 fn_80095EB0(StateEvent*);
    s32 UpdateUntilledPlotSoil(StateEvent*);
    s32 DispatchUntilledPlotEvents(StateEvent*);
    s32 HandleUntilledPlotRequest(StateEvent*);
    s32 FinishCropWatering(StateEvent*);
    s32 FinishFarmSoilTreatment(StateEvent*);
    s32 DispatchFarmActionCompletion(StateEvent*);
    s32 FinishFarmHoeAction(StateEvent*);
    s32 TryOpenCropInspection(StateEvent*);
    s32 EnterTilledPlot(StateEvent*);
    s32 TryExpireTilledPlot(StateEvent*);
    s32 UpdateTilledPlotSoil(StateEvent*);
    s32 DispatchTilledPlotEvents(StateEvent*);
    s32 HandleTilledPlotRequest(StateEvent*);
    s32 FinishCropPlanting(StateEvent*);
    s32 EnterFoliageCropSeedStage(StateEvent*);
    s32 TrySproutFoliageCrop(StateEvent*);
    s32 UpdateFoliageCropSeedGrowth(StateEvent*);
    s32 DispatchFoliageCropSeedEvents(StateEvent*);
    s32 HandleFoliageCropSeedRequest(StateEvent*);
    s32 EnterFoliageCropSproutStage(StateEvent*);
    s32 TryAdvanceFoliageCropSprout(StateEvent*);
    s32 UpdateFoliageCropSproutGrowth(StateEvent*);
    s32 DispatchFoliageCropSproutEvents(StateEvent*);
    s32 HandleFoliageCropSproutRequest(StateEvent*);
    s32 FinishFarmSickleAction(StateEvent*);
    s32 EnterFoliageCropGrowthStage2(StateEvent*);
    s32 TryAdvanceFoliageCropGrowthStage2(StateEvent*);
    s32 UpdateFoliageCropGrowthStage2(StateEvent*);
    s32 DispatchFoliageCropGrowthStage2Events(StateEvent*);
    s32 HandleFoliageCropGrowthStage2Request(StateEvent*);
    s32 EnterFoliageCropGrowthStage3(StateEvent*);
    s32 TryAdvanceFoliageCropGrowthStage3(StateEvent*);
    s32 UpdateFoliageCropGrowthStage3(StateEvent*);
    s32 DispatchFoliageCropGrowthStage3Events(StateEvent*);
    s32 HandleFoliageCropGrowthStage3Request(StateEvent*);
    s32 EnterFoliageCropGrowthStage4(StateEvent*);
    s32 TryAdvanceFoliageCropGrowthStage4(StateEvent*);
    s32 UpdateFoliageCropGrowthStage4(StateEvent*);
    s32 DispatchFoliageCropGrowthStage4Events(StateEvent*);
    s32 HandleFoliageCropGrowthStage4Request(StateEvent*);
    s32 EnterUnripeFoliageCrop(StateEvent*);
    s32 TryRipenFoliageCrop(StateEvent*);
    s32 UpdateUnripeFoliageCropGrowth(StateEvent*);
    s32 DispatchUnripeFoliageCropEvents(StateEvent*);
    s32 HandleUnripeFoliageCropRequest(StateEvent*);
    s32 EnterRipeFoliageCrop(StateEvent*);
    s32 TryAdvanceRipeFoliageCrop(StateEvent*);
    s32 UpdateRipeFoliageCropGrowth(StateEvent*);
    s32 DispatchRipeFoliageCropEvents(StateEvent*);
    s32 HandleRipeFoliageCropRequest(StateEvent*);
    s32 FinishFoliageCropHoeAction(StateEvent*);
    s32 FinishFoliageCropSickleAction(StateEvent*);
    s32 FinishFoliageCropHarvest(StateEvent*);
    s32 EnterLateFoliageCropStage(StateEvent*);
    s32 TryAdvanceLateFoliageCrop(StateEvent*);
    s32 UpdateLateFoliageCropGrowth(StateEvent*);
    s32 DispatchLateFoliageCropEvents(StateEvent*);
    s32 HandleLateFoliageCropRequest(StateEvent*);
    s32 EnterFinalFoliageCropStage(StateEvent*);
    s32 TryExpireFoliageCrop(StateEvent*);
    s32 UpdateFinalFoliageCropGrowth(StateEvent*);
    s32 DispatchFinalFoliageCropEvents(StateEvent*);
    s32 HandleFinalFoliageCropRequest(StateEvent*);
    s32 EnterRootCropSeedStage(StateEvent*);
    s32 TrySproutRootCrop(StateEvent*);
    s32 UpdateRootCropSeedGrowth(StateEvent*);
    s32 DispatchRootCropSeedEvents(StateEvent*);
    s32 HandleRootCropSeedRequest(StateEvent*);
    s32 EnterRootCropSproutStage(StateEvent*);
    s32 TryAdvanceRootCropSprout(StateEvent*);
    s32 UpdateRootCropSproutGrowth(StateEvent*);
    s32 DispatchRootCropSproutEvents(StateEvent*);
    s32 HandleRootCropSproutRequest(StateEvent*);
    s32 EnterRootCropGrowthStage2(StateEvent*);
    s32 TryAdvanceRootCropGrowthStage2(StateEvent*);
    s32 UpdateRootCropGrowthStage2(StateEvent*);
    s32 DispatchRootCropGrowthStage2Events(StateEvent*);
    s32 HandleRootCropGrowthStage2Request(StateEvent*);
    s32 EnterRootCropGrowthStage3(StateEvent*);
    s32 TryAdvanceRootCropGrowthStage3(StateEvent*);
    s32 UpdateRootCropGrowthStage3(StateEvent*);
    s32 DispatchRootCropGrowthStage3Events(StateEvent*);
    s32 HandleRootCropGrowthStage3Request(StateEvent*);
    s32 EnterRootCropGrowthStage4(StateEvent*);
    s32 TryAdvanceRootCropGrowthStage4(StateEvent*);
    s32 UpdateRootCropGrowthStage4(StateEvent*);
    s32 DispatchRootCropGrowthStage4Events(StateEvent*);
    s32 HandleRootCropGrowthStage4Request(StateEvent*);
    s32 EnterRipeRootCrop(StateEvent*);
    s32 TryAdvanceRipeRootCrop(StateEvent*);
    s32 UpdateRipeRootCropGrowth(StateEvent*);
    s32 DispatchRipeRootCropEvents(StateEvent*);
    s32 HandleRipeRootCropRequest(StateEvent*);
    s32 FinishRootCropHoeAction(StateEvent*);
    s32 FinishRootCropSickleAction(StateEvent*);
    s32 FinishRootCropHarvest(StateEvent*);
    s32 EnterFinalRootCropStage(StateEvent*);
    s32 TryExpireRootCrop(StateEvent*);
    s32 UpdateFinalRootCropGrowth(StateEvent*);
    s32 DispatchFinalRootCropEvents(StateEvent*);
    s32 HandleFinalRootCropRequest(StateEvent*);
    s32 EnterTreeSeedStage(StateEvent*);
    s32 TrySproutTreeSeed(StateEvent*);
    s32 UpdateTreeSeedGrowth(StateEvent*);
    s32 DispatchTreeSeedEvents(StateEvent*);
    s32 HandleTreeSeedRequest(StateEvent*);
    s32 EnterTreeSproutStage(StateEvent*);
    s32 TryAdvanceTreeSprout(StateEvent*);
    s32 UpdateTreeSproutGrowth(StateEvent*);
    s32 DispatchTreeSproutEvents(StateEvent*);
    s32 HandleTreeSproutRequest(StateEvent*);
    s32 EnterTreeGrowthStage2(StateEvent*);
    s32 TryAdvanceTreeGrowthStage2(StateEvent*);
    s32 UpdateTreeGrowthStage2(StateEvent*);
    s32 DispatchTreeGrowthStage2Events(StateEvent*);
    s32 HandleTreeGrowthStage2Request(StateEvent*);
    s32 EnterTreeGrowthStage3(StateEvent*);
    s32 TryFinishTreeGrowth(StateEvent*);
    s32 UpdateTreeGrowthStage3(StateEvent*);
    s32 DispatchTreeGrowthStage3Events(StateEvent*);
    s32 HandleTreeGrowthStage3Request(StateEvent*);
    s32 FinishTreeHoeAction(StateEvent*);
    s32 FinishTreeSickleAction(StateEvent*);
    s32 EnterOutOfSeasonTree(StateEvent*);
    s32 TryStartTreeFruitSeason(StateEvent*);
    s32 UpdateOutOfSeasonTreeQuality(StateEvent*);
    s32 DispatchOutOfSeasonTreeEvents(StateEvent*);
    s32 HandleOutOfSeasonTreeRequest(StateEvent*);
    s32 HandleTreeShakeAction(StateEvent*);
    s32 EnterFruitingTree(StateEvent*);
    s32 UpdateFruitingTreeSeason(StateEvent*);
    s32 UpdateFruitingTreeLayersAndAge(StateEvent*);
    s32 DispatchFruitingTreeEvents(StateEvent*);
    s32 HandleFruitingTreeRequest(StateEvent*);
};

typedef s32 (ObjectFarm::*FarmCallback)(StateEvent*);

struct FarmAction {
    FarmCallback phase[3];
};

struct FarmState {
    FarmCallback callbacks[4];
    FarmAction actions[8];
};

extern FarmState objectFarmTable[];

#endif
