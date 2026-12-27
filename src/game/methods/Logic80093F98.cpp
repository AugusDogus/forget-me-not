#include "dolphin/mtx.h"
#include "game/CropItem.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/states/ObjectFarm.h"

typedef ObjectFarm CropPlot;
typedef CropGraphic CropDisplay;
typedef CropSave CropRecordState;
typedef LayerMask CropLayerMask;
typedef FruitMask CropFruitMask;
#else
struct CropRecordState {
    u8 fields[4];
    s16 seed;
    u8 fields06[0x24 - 6];
    PriorityMask flags;

    bool Assign(u32 bit, bool value) {
        flags[bit].value = value;
        return flags[bit].value != 0;
    }

    s32 FruitValue() const {
        const bool enabled = flags.Get(2) != 0;
        s32 value = 0;
        if (enabled) {
            value = 2;
        }
        return value;
    }
};

extern "C" {
void FillCropLayerMask(PackedArray*, bool);
void FillCropFruitMask(PackedArray*, s32);
}

struct CropLayers : BitMask<2> {
    CropLayers() {
        Clear();
    }
};

struct CropLayerMask : CropLayers {
    explicit CropLayerMask(bool visible) {
        FillCropLayerMask(this, visible);
    }
};

struct CropFruitArray : PackedArray {
    u8 storage[8];

    CropFruitArray() : PackedArray(2, sizeof(storage), storage, 0) {}
};

struct CropFruitValues : CropFruitArray {
    CropFruitValues() {
        Clear();
    }
};

struct CropFruitMask : CropFruitValues {
    explicit CropFruitMask(s32 value) {
        FillCropFruitMask(this, value);
    }
};

struct CropDisplay;

struct CropMethods {
    void (CropDisplay::*setCrop)(const CropItem&);
    void (CropDisplay::*setStage)(s32);
    u8 fields18[0x30 - 0x18];
    void (CropDisplay::*setLayers)(const PackedArray&);
    void (CropDisplay::*setFruit)(const PackedArray&);
};

struct CropDisplayBase {
    virtual ~CropDisplayBase() {}
    virtual void Draw(MtxPtr view, const Vec* position) = 0;
};

struct CropDisplayPart {
    virtual ~CropDisplayPart();
    u8 fields[0x48];
};

struct CropDisplay : CropDisplayBase {
    virtual ~CropDisplay();
    virtual void Draw(MtxPtr view, const Vec* position);

    u8 fields[0x30];
    CropDisplayPart part;
    CropLayerMask layers;
    CropFruitMask fruit;
    u8 fieldsBC[8];
    CropMethods* methods;
    u8 fieldsC8[0x180 - 0xC8];

    void SetCrop(const CropItem& item) {
        (this->*methods->setCrop)(item);
    }

    void SetStage(s32 stage) {
        (this->*methods->setStage)(stage);
    }

    void SetLayers(const PackedArray& mask) {
        (this->*methods->setLayers)(mask);
    }

    void SetFruit(const PackedArray& mask) {
        (this->*methods->setFruit)(mask);
    }
};

struct CropPlot {
    u8 fields[0x70];
    void* plot;
    u8 fields74[0xAC - 0x74];
    CropDisplay visual;
    struct {
        u8 fields22C[9];
        u8 state;
    } ground;
    struct {
        u8 fields236[0x250 - 0x236];
        bool enabled;
    } collision;

    void Activate() {
        ground.state = 2;
        collision.enabled = true;
    }
};

#endif

extern "C" {
CropRecordState* GetCropActorSave(CropPlot*);
void CheckCropTreeCrowding(CropPlot*);
bool SetFarmPlotSeed(CropPlot*, s32);
bool CanCropGrowOnPlot(const void*, const CropItem&);
void SetCropGrowthStage(CropRecordState*, s32);
void ResetCropGrowth(CropRecordState*);
void StartUnsuitableCropTimer(CropRecordState*);
u8 SetTilledPlotDays(CropRecordState*, s32);
void ResetCropGraphic(CropDisplay*);
}

#ifndef AWL_HOST
CropDisplay::~CropDisplay() {
    ResetCropGraphic(this);
}
#endif

extern "C" {
void EnterUntilledPlot(CropPlot* plot, bool restore) {
    if (!restore) {
        CropRecordState* crop = GetCropActorSave(plot);
        crop->Assign(0, false);
        crop->Assign(3, false);
        ResetCropGrowth(crop);
    }
    ResetCropGraphic(&plot->visual);
    plot->ground.state = 0;
    plot->collision.enabled = false;
}

void EnterTilledPlot(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetFarmPlotSeed(plot, 0);
        SetTilledPlotDays(crop, 0);
        crop->Assign(3, false);
        ResetCropGrowth(crop);
    }
    ResetCropGraphic(&plot->visual);
    const u8 enabled = crop->flags.Get(0) != 0;
    plot->ground.state = enabled ? 3 : 1;
    plot->collision.enabled = false;
}

void EnterFoliageCropSeedStage(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    CropItem item(crop->seed);
    if (!restore) {
        SetCropGrowthStage(crop, 0);
        crop->Assign(0, false);
        crop->Assign(3, false);
        crop->Assign(2, false);
        if (!CanCropGrowOnPlot(plot->plot, item)) {
            StartUnsuitableCropTimer(crop);
        }
    }
    ResetCropGraphic(&plot->visual);
    plot->Activate();
}

void EnterFoliageCropSproutStage(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        crop->Assign(3, true);
        SetCropGrowthStage(crop, 1);
        CropItem item(crop->seed);
        plot->visual.SetCrop(item);
    }
    plot->visual.SetStage(1);
    plot->Activate();
}

void EnterFoliageCropGrowthStage2(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 2);
    }
    plot->visual.SetStage(2);
    plot->Activate();
}

void EnterFoliageCropGrowthStage3(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 3);
    }
    plot->visual.SetStage(3);
    plot->ground.state = 2;
    CheckCropTreeCrowding(plot);
    plot->collision.enabled = true;
}

void EnterFoliageCropGrowthStage4(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 4);
    }
    plot->visual.SetStage(4);
    plot->visual.SetLayers(CropLayerMask(true));
    plot->Activate();
}

void EnterUnripeFoliageCrop(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 5);
    }
    plot->visual.SetStage(5);
    plot->visual.SetFruit(CropFruitMask(1));
    plot->Activate();
}

void EnterRipeFoliageCrop(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 6);
        crop->Assign(2, true);
    }
    plot->visual.SetStage(5);
    plot->visual.SetFruit(CropFruitMask(crop->FruitValue()));
    plot->Activate();
}

void EnterLateFoliageCropStage(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 7);
    }
    plot->visual.SetStage(6);
    plot->visual.SetFruit(CropFruitMask(crop->FruitValue()));
    plot->Activate();
}

void EnterFinalFoliageCropStage(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 8);
        crop->Assign(2, false);
    }
    plot->visual.SetStage(7);
    plot->visual.SetFruit(CropFruitMask(0));
    plot->Activate();
}

void EnterRootCropSeedStage(CropPlot* plot, bool restore) {
    if (!restore) {
        CropRecordState* crop = GetCropActorSave(plot);
        SetCropGrowthStage(crop, 0);
        crop->Assign(0, false);
        crop->Assign(2, false);
        crop->Assign(3, false);
        if (!CanCropGrowOnPlot(plot->plot, CropItem(crop->seed))) {
            StartUnsuitableCropTimer(crop);
        }
    }
    ResetCropGraphic(&plot->visual);
    plot->Activate();
}

void EnterRootCropSproutStage(CropPlot* plot, bool restore) {
    CropRecordState* crop = GetCropActorSave(plot);
    if (!restore) {
        SetCropGrowthStage(crop, 1);
        crop->Assign(3, true);
        CropItem item(crop->seed);
        plot->visual.SetCrop(item);
    }
    plot->visual.SetStage(1);
    plot->Activate();
}

void EnterRootCropGrowthStage2(CropPlot* plot, bool restore) {
    EnterFoliageCropGrowthStage2(plot, restore);
}

void EnterRootCropGrowthStage3(CropPlot* plot, bool restore) {
    EnterFoliageCropGrowthStage3(plot, restore);
}

void EnterRootCropGrowthStage4(CropPlot* plot, bool restore) {
    EnterFoliageCropGrowthStage4(plot, restore);
}
}
