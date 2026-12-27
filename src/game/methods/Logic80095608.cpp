#include "game/CropItem.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/states/ObjectFarm.h"
typedef ObjectFarm CropController;
typedef CropSave CropPlot;
typedef FarmRequest CropEvent;
#else
struct CropGraphic;

struct CropHandlers {
    void (CropGraphic::*setCrop)(const CropItem&);
    void (CropGraphic::*setStage)(s32);
    void (CropGraphic::*setState)(s32);
    void (CropGraphic::*setSeason)(s32);
    void (CropGraphic::*setLayers)(const PackedArray&);
    void (CropGraphic::*setFruit)(const PackedArray&);
};

struct CropGraphic {
    u8 data[0xC4];
    CropHandlers* handlers;
};

struct CropHandle {
    u32 field00;
    s32 id;
};

struct CropController {
    u8 field00[0x14];
    CropHandle* handle;
    u8 field18[0x74];
    PriorityMask flags;
    u8 fieldA8[4];
    CropGraphic visual;
    u8 field174[0xC1];
    u8 state;
    u8 field236[0x1A];
    bool active;
};

struct CropPlot {
    u8 field00[4];
    s16 seed;
    u8 field06[0x1E];
    PriorityMask flags;
};

struct CropEvent {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    CropEvent(s32 target, s32 kind, s32 sender, s32 item)
        : sender(sender), kind(kind), data(NULL), item(item), target(target), group(-1),
          field18(-1), field1C(0), position(origin), radius(0.0f) {}

    virtual ~CropEvent() {}
};
#endif

extern "C" {
CropPlot* GetCropActorSave(CropController*);
CropController* BeginFarmAction(CropController*, s8);
s32 HandleCommonFarmRequest(CropController*, const CropEvent*);
bool SetFarmPlotSeed(CropController*, s32);
bool IsTreeShakeFinished(CropGraphic*);
s32 SendActorMessage(const CropEvent&);
// ProduceId returns the signed halfword already extended to a full register.
CropItemShort GetCropProduceId(const CropItem&);
void DispatchPendingFarmEvents(CropController*, u32);
}

static inline void ClearHarvest(CropController* self) {
    self->flags[0].value = 0;
}

static inline void OnHarvest(CropController* self, u32 events) {
    if (self->flags[0].value != 0 && IsTreeShakeFinished(&self->visual)) {
        GetCropActorSave(self);
#ifdef AWL_HOST
        bool accepted = FieldEvent(1, 28, self->id).Send() == 0;
#else
        bool accepted = SendActorMessage(CropEvent(1, 28, self->handle->id, 0)) == 0;
#endif
        if (accepted) {
            ClearHarvest(self);
        }
    }
    DispatchPendingFarmEvents(self, events);
}

static inline s32 OnSingleTool(CropController* self, const CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (int(itemTable[event->item].category)) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

static inline s32 OnTools(CropController* self, const CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (int(itemTable[event->item].category)) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case 2:
            BeginFarmAction(self, 5);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

static inline void SendProduce(CropController* self, const CropEvent* event, CropPlot* plot) {
    s32 produce = GetCropProduceId(CropItem(plot->seed));
#ifdef AWL_HOST
    FieldEvent reply(event->field00, 29, self->id);
    reply.item = produce;
    reply.Send();
#else
    SendActorMessage(CropEvent(event->sender, 29, self->handle->id, produce));
#endif
    BeginFarmAction(self, 6);
}

static inline s32 OnMature(CropController* self, const CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (int(itemTable[event->item].category)) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case 2:
            BeginFarmAction(self, 5);
            return 0;
        }
        break;
    case 3:
        if (GetCropActorSave(self)->flags.Get(2)) {
            CropPlot* plot = GetCropActorSave(self);
            SendProduce(self, event, plot);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

static inline s32 OnFruit(CropController* self, const CropEvent* event) {
    CropPlot* plot = GetCropActorSave(self);
    switch (event->kind) {
    case 1:
        switch (int(itemTable[event->item].category)) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case 2:
            if (plot->flags.Get(3)) {
                BeginFarmAction(self, 5);
                return 0;
            }
            break;
        }
        break;
    case 3:
        if (plot->flags.Get(2) && plot->flags.Get(3)) {
            SendProduce(self, event, plot);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

extern "C" {
s32 HandleUntilledPlotRequest(CropController* self, const CropEvent* event) {
    switch (event->kind) {
    case 1:
        if (int(itemTable[event->item].category) == 1 && GetCropActorSave(self)->flags.Get(1)) {
            BeginFarmAction(self, 3);
            return 0;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

s32 HandleTilledPlotRequest(CropController* self, const CropEvent* event) {
    switch (event->kind) {
    case 1:
        switch (int(itemTable[event->item].category)) {
        case 1:
            BeginFarmAction(self, 3);
            return 0;
        case Seed:
            if (SetFarmPlotSeed(self, event->item)) {
                BeginFarmAction(self, 4);
                return 0;
            }
            break;
        }
        break;
    }
    return HandleCommonFarmRequest(self, event);
}

void DispatchOutOfSeasonTreeEvents(CropController* self, u32 events) {
    OnHarvest(self, events);
}

void DispatchFruitingTreeEvents(CropController* self, u32 events) {
    OnHarvest(self, events);
}

s32 HandleFoliageCropSeedRequest(CropController* self, const CropEvent* event) {
    return OnSingleTool(self, event);
}

s32 HandleRootCropSeedRequest(CropController* self, const CropEvent* event) {
    return OnSingleTool(self, event);
}

s32 HandleTreeSeedRequest(CropController* self, const CropEvent* event) {
    return OnSingleTool(self, event);
}

s32 HandleFoliageCropSproutRequest(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleFoliageCropGrowthStage2Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleFoliageCropGrowthStage3Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleFoliageCropGrowthStage4Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleUnripeFoliageCropRequest(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleFinalFoliageCropRequest(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleRootCropSproutRequest(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleRootCropGrowthStage2Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleRootCropGrowthStage3Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleRootCropGrowthStage4Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleTreeSproutRequest(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleTreeGrowthStage2Request(CropController* self, const CropEvent* event) {
    return OnTools(self, event);
}

s32 HandleRipeFoliageCropRequest(CropController* self, const CropEvent* event) {
    return OnMature(self, event);
}

s32 HandleLateFoliageCropRequest(CropController* self, const CropEvent* event) {
    return OnMature(self, event);
}

s32 HandleRipeRootCropRequest(CropController* self, const CropEvent* event) {
    return OnFruit(self, event);
}

s32 HandleFinalRootCropRequest(CropController* self, const CropEvent* event) {
    return OnFruit(self, event);
}
}

#ifndef AWL_HOST
struct LayerBits : BitMask<2> {
    LayerBits() {
        Clear();
    }
};

struct LayerMask;
struct FruitMask;

extern "C" {
void FillCropLayerMask(LayerMask*, bool);
void FillCropFruitMask(FruitMask*, s32);
}

struct LayerMask : LayerBits {
    explicit LayerMask(bool enabled) {
        FillCropLayerMask(this, enabled);
    }
};

struct FruitArray : PackedArray {
    u8 storage[8];

    FruitArray() : PackedArray(2, 8, storage, 0) {}
};

struct FruitValues : FruitArray {
    FruitValues() {
        Clear();
    }
};

struct FruitMask : FruitValues {
    explicit FruitMask(s32 value) {
        FillCropFruitMask(this, value);
    }
};

#endif

extern "C" {
void SetCropGrowthStage(CropPlot*, s32);
void ResetCropGraphic(CropGraphic*);
void CheckCropTreeCrowding(CropController*);
s32 GetTreeSeasonIndex(const GameTime*);
void ResetTreeLayerCycle(CropPlot*);
void InitializeTreeFruitSlots(CropPlot*);
LayerMask GetTreeLayerSnapshot(CropPlot*);
FruitMask BuildTreeFruitMask(CropPlot*);
bool RollCropStageAdvance(CropPlot*);
#ifdef AWL_HOST
s32 EnterCropActorState(CropController*, s32, StateEvent*);
#else
void EnterCropActorState(CropController*, s32, bool);
#endif
void DropReadyTreeFruit(CropPlot*, CropGraphic*);
void AdvanceTreeFruitStages(CropPlot*);
void AdvanceTreeLayerCycle(CropPlot*);
void ApplySoilFertilizer(CropController*);
void AgeTreeFruitSlots(CropPlot*);
}

// Reading through a fresh proxy observes the committed bit.
static inline bool Mark(CropPlot* plot, u32 index, bool value) {
    plot->flags[index].value = value;
    return plot->flags[index].value != 0;
}

static inline void SetStage(CropController* self, s32 stage) {
    (self->visual.*self->visual.handlers->setStage)(stage);
}

static inline void SetSeason(CropController* self, const GameTime* time) {
    (self->visual.*self->visual.handlers->setSeason)(GetTreeSeasonIndex(time));
}

static inline void ClearLayers(CropController* self) {
    (self->visual.*self->visual.handlers->setLayers)(LayerMask(false));
}

static inline void ClearFruit(CropController* self) {
    (self->visual.*self->visual.handlers->setFruit)(FruitMask(0));
}

static inline void SetLayers(CropController* self, CropPlot* plot) {
    (self->visual.*self->visual.handlers->setLayers)(GetTreeLayerSnapshot(plot));
}

static inline void SetFruit(CropController* self, CropPlot* plot) {
    (self->visual.*self->visual.handlers->setFruit)(BuildTreeFruitMask(plot));
}

static inline void Activate(CropController* self) {
#ifdef AWL_HOST
    self->Activate();
#else
    self->state = 2;
    self->active = true;
#endif
}

extern "C" {
void EnterRipeRootCrop(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        SetCropGrowthStage(plot, 6);
        Mark(plot, 2, true);
    }
    (self->visual.*self->visual.handlers->setLayers)(LayerMask(false));
    SetStage(self, 5);
    Activate(self);
}

void EnterFinalRootCropStage(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        SetCropGrowthStage(plot, 8);
    }
    ClearLayers(self);
    SetStage(self, 7);
    Activate(self);
}

void EnterTreeSeedStage(CropController* self, bool resume) {
    if (!resume) {
        CropPlot* plot = GetCropActorSave(self);
        SetCropGrowthStage(plot, 0);
        Mark(plot, 0, false);
        Mark(plot, 3, false);
    }
    ResetCropGraphic(&self->visual);
    Activate(self);
}

void EnterTreeSproutStage(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        SetCropGrowthStage(plot, 1);
        Mark(plot, 3, true);
        CropItem crop(plot->seed);
        (self->visual.*self->visual.handlers->setCrop)(crop);
    }
    SetStage(self, 1);
    Activate(self);
}

void EnterTreeGrowthStage2(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        SetCropGrowthStage(plot, 2);
    }
    SetStage(self, 2);
#ifdef AWL_HOST
    self->ground.state = 2;
    CheckCropTreeCrowding(self);
    self->collision.enabled = true;
#else
    self->state = 2;
    CheckCropTreeCrowding(self);
    self->active = true;
#endif
}

void EnterTreeGrowthStage3(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        SetCropGrowthStage(plot, 3);
    }
    SetStage(self, 3);
    SetSeason(self, gClock);
    Activate(self);
}

void EnterOutOfSeasonTree(CropController* self, bool) {
    SetStage(self, 4);
    SetSeason(self, gClock);
    ClearLayers(self);
    ClearFruit(self);
    Activate(self);
}

void EnterFruitingTree(CropController* self, bool resume) {
    CropPlot* plot = GetCropActorSave(self);
    if (!resume) {
        ResetTreeLayerCycle(plot);
        InitializeTreeFruitSlots(plot);
    }
    SetSeason(self, gClock);
    SetLayers(self, plot);
    SetFruit(self, plot);
    Activate(self);
}

void TryFinishTreeGrowth(CropController* self, u32 events) {
    const GameTime* time = gClock;
    if (events & 0x10) {
        SetSeason(self, time);
    }
    if (events & 0x30) {
        CropPlot* plot = GetCropActorSave(self);
        if (RollCropStageAdvance(plot)) {
            s32 seed = plot->seed;
            if (!CropItem(seed).TreeInSeason(time->Season())) {
                EnterCropActorState(self, 23, 0);
            }
        }
    }
}

static inline bool InSeason(s32 seed, const GameTime* time) {
    return CropItem(seed).TreeInSeason(time->Season());
}

void TryStartTreeFruitSeason(CropController* self, u32 events) {
    const GameTime* time = gClock;
    if (events & 0x10) {
        SetSeason(self, time);
    }
    if ((events & 0x10) && InSeason(GetCropActorSave(self)->seed, time)) {
        EnterCropActorState(self, 24, 0);
    }
}

static inline bool RefreshSeason(CropController* self, CropPlot* plot) {
    const GameTime* time = gClock;
    SetSeason(self, time);
    return InSeason(plot->seed, time);
}

void UpdateFruitingTreeSeason(CropController* self, u32 events) {
    CropPlot* plot = GetCropActorSave(self);
    if ((events & 0x10) && !RefreshSeason(self, plot)) {
        EnterCropActorState(self, 23, 0);
        return;
    }
    if (events & 1) {
        DropReadyTreeFruit(plot, &self->visual);
        SetFruit(self, plot);
    }
    if (events & 4) {
        AdvanceTreeFruitStages(plot);
        SetFruit(self, plot);
    }
}

void UpdateFruitingTreeLayersAndAge(CropController* self, u32 events) {
    CropPlot* plot = GetCropActorSave(self);
    if (events & 0x30) {
        AdvanceTreeLayerCycle(plot);
        SetLayers(self, plot);
    }
    if (events & 4) {
        ApplySoilFertilizer(self);
        AgeTreeFruitSlots(plot);
    }
}
}
