#pragma once

#include "game/CropModels.h"
#include "game/states/ObjectFarm.h"
#include "sdk/farm_work.h"

typedef ObjectFarm CropTile;
typedef CropGraphic CropPlant;
typedef PlotGraphic CropGround;
typedef FarmWorkPool CropResources;

template <u32 Bytes> struct CropMask : BitMask<Bytes> {
    CropMask() { this->Clear(); }
    PriorityBit operator[](u32 index) {
        return PriorityBit(PackedArray::operator[](index));
    }
};

typedef CropMask<27> CropPlotMask;
typedef CropMask<5> CropRowMask;
typedef CropMask<1> CropSmallMask;

struct CropField;
extern "C" CropField* gCropField;

struct CropField : TaskLinks, Singleton<CropField, &gCropField> {
    CropField();
    virtual ~CropField();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);

    enum { Count = 210 };

    CropGroup* groups;
    CropTile* tiles;
    CropPlotMask visible;
    CropRowMask visibleRows[3];
    CropSmallMask visibleSmall;
    CropPlotMask active;
    CropRowMask activeRows[3];
    CropSmallMask activeSmall;
    CropModels models;
    CropResources resources;
    RareEffectManager* effects;
    CropPlant plants[4];
    CropGround ground;

    bool Ready() const {
        return groups && tiles;
    }
};

extern "C" {
void InitializeCropField(CropField*);
void ResetCropFieldRecords(CropField*, u32 mode);
void ReleaseCropField(CropField*);
void AttachCropPlotCollisions(CropField*);
void DetachCropPlotCollisions(CropField*);
}
