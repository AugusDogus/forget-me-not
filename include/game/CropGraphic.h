#ifndef GAME_CROP_GRAPHIC_H
#define GAME_CROP_GRAPHIC_H

#include "dolphin/mtx.h"
#include "game/CropItem.h"
#include "game/Task.h"

struct ActorModel;
struct CropGraphic;
struct CropModel;
struct CropModels;
struct GplInstance;
struct RareEffect;
struct TreeModels;

// The renderer stores two bits per fruit joint and one per layer.
struct FruitArray : PackedArray {
    u8 storage[8];

    FruitArray() : PackedArray(2, sizeof(storage), storage, 0) {}
};

struct FruitValues : FruitArray {
    FruitValues();
    FruitValues(const FruitValues& other);
};

struct FruitMask : FruitValues {
    explicit FruitMask(s32 value);
    void Fill(s32 value);
};

struct LayerBits : PackedBits {
    u8 storage[2];

    LayerBits() : PackedBits(sizeof(storage), storage) {}
};

struct LayerValues : LayerBits {
    LayerValues();
    LayerValues(const LayerValues& other);
    virtual ~LayerValues();
};

struct LayerMask : LayerValues {
    explicit LayerMask(u8 value);
    virtual ~LayerMask();
    void Fill(u8 value);
};

inline FruitValues::FruitValues() {
    Clear();
}

inline FruitValues::FruitValues(const FruitValues& other) {
    Copy(other);
}

inline FruitMask::FruitMask(s32 value) {
    Fill(value);
}

inline LayerValues::LayerValues() {
    Clear();
}

inline LayerValues::LayerValues(const LayerValues& other) {
    Copy(other);
}

inline LayerMask::LayerMask(u8 value) {
    Fill(value);
}

struct GraphicsBase {
    GraphicsBase() : models(NULL) {}
    virtual ~GraphicsBase();
    virtual void Draw(Mtx, const Vec&) = 0;

    CropModels* models;
};

struct CropHandlers {
    void (CropGraphic::*setCrop)(const CropItem&);
    void (CropGraphic::*setStage)(s32);
    void (CropGraphic::*setState)(s32);
    void (CropGraphic::*setSeason)(s32);
    void (CropGraphic::*setLayers)(const PackedArray&);
    void (CropGraphic::*setFruit)(const PackedArray&);
    void (CropGraphic::*setPose)(const Vec&, f32);
    void (CropGraphic::*update)();
    void (CropGraphic::*draw)(const Mtx);
};

// The crop renderer uses the same transform as the wind effects.
struct Sway {
    enum Mode { Periodic, Spatial };

    Sway();
    virtual ~Sway();

    Mode mode;
    s32 frame, period;
    Vec axis;
    Vec direction;
    f32 amplitude;
    Vec first;
    Vec second;
    f32 blend;
};

struct CropGraphic : GraphicsBase {
    CropGraphic();
    virtual ~CropGraphic();

    CropItem crop;
    s8 stage, state, season, animation;
    Vec position;
    f32 yaw;
    Vec pivot;
    f32 strength;
    Sway sway;
    bool stopped;
    LayerMask layers;
    FruitMask fruit;
    ActorModel* model;
    GplInstance* object;
    CropHandlers* handlers;
    RareEffect* effect;
    void* memory;
    void* storage;
    u8* vertices;
    GplInstance* layerObjects[10];
    GplInstance* fruitObjects[32];

    virtual void Draw(Mtx view, const Vec&);

#ifdef AWL_HOST
    void SetCrop(const CropItem& item) { (this->*handlers->setCrop)(item); }
    void SetStage(s32 value) { (this->*handlers->setStage)(value); }
    void SetState(s32 value) { (this->*handlers->setState)(value); }
    void SetLayers(const PackedArray& mask) { (this->*handlers->setLayers)(mask); }
    void SetFruit(const PackedArray& mask) { (this->*handlers->setFruit)(mask); }
#endif

    void SetFoliageCropItem(const CropItem&);
    void SetFoliageCropStage(s32);
    void SetFoliageCropCondition(s32);
    void IgnoreFoliageCropSeason(s32);
    void SetFoliageCropLayers(const PackedArray&);
    void SetFoliageCropFruit(const PackedArray&);
    void SetFoliageCropPose(const Vec&, f32);
    void AdvanceFoliageCrop();
    void DrawFoliageCrop(const Mtx);
    void SetRootCropItem(const CropItem&);
    void SetRootCropStage(s32);
    void SetRootCropCondition(s32);
    void IgnoreRootCropSeason(s32);
    void SetRootCropLayers(const PackedArray&);
    void SetRootCropFruit(const PackedArray&);
    void SetRootCropPose(const Vec&, f32);
    void AdvanceRootCrop();
    void DrawRootCrop(const Mtx);
    void SetTreeAItem(const CropItem&);
    void SetTreeAStage(s32);
    void SetTreeACondition(s32);
    void SetTreeASeason(s32);
    void SetTreeALayers(const PackedArray&);
    void SetTreeAFruit(const PackedArray&);
    void IgnoreTreeAPose(const Vec&, f32);
    void UpdateTreeASway();
    void DrawTreeA(const Mtx);
    void SetTreeBItem(const CropItem&);
    void SetTreeBStage(s32);
    void SetTreeBCondition(s32);
    void SetTreeBSeason(s32);
    void SetTreeBLayers(const PackedArray&);
    void SetTreeBFruit(const PackedArray&);
    void IgnoreTreeBPose(const Vec&, f32);
    void UpdateTreeBSway();
    void DrawTreeB(const Mtx);
    void SelectCropGraphicHandlers(const CropItem&);
    void IgnoreInactiveCropStage(s32);
    void IgnoreInactiveCropCondition(s32);
    void IgnoreInactiveCropSeason(s32);
    void IgnoreInactiveCropLayers(const PackedArray&);
    void IgnoreInactiveCropFruit(const PackedArray&);
    void IgnoreInactiveCropPose(const Vec&, f32);
    void SkipInactiveCropUpdate();
    void SkipInactiveCropDraw(const Mtx);

    void UpdateEffect();
    void Reset();
    void Advance();
    void Draw(const Mtx view);
    void UpdateFruit(const PackedArray& values);
    void UpdateSway();
    void UpdateLayers(const PackedArray& values, int index);

    void SetPose(const Vec& point, f32 angle);
    void SetPose(f32 scale);
    void BuildTree(TreeModels& trees, int index, int growth, f32 scale);
    void SetTree(int growth, int index);
    bool LayersEmpty(const PackedArray& values) const;
    void UpdateLayers(const PackedArray& values, CropModel* source);
    int TextureIndex(const CropItem& item, int condition, int growth) const;
    int CurrentFruitState() const;
    void SetCropModel(int growth, int index, CropModel* source);
    void SetCropTexture(CropModel* source);
};

struct PlotGraphic : GraphicsBase {
    PlotGraphic();
    virtual ~PlotGraphic();
    virtual void Draw(Mtx, const Vec&);

    s8 soil, state, stage, color;
    u8 edges;
};

extern "C" {
s32 GetCropHandlerIndex(const CropItem*);
CropModel* GetFoliageCropModel(const CropGraphic*, const CropItem&);
CropModel* GetRootCropModel(const CropGraphic*, const CropItem&);
void SetFoliageCropModelStage(CropGraphic*, int stage, int index, CropModel*);
void SetRootCropModelStage(CropGraphic*, int stage, int index, CropModel*);
void SetCropGraphicItem(CropGraphic*, const CropItem&, CropModel*);
void SetCropGraphicCondition(CropGraphic*, int condition, CropModel*);
void UpdateCropGraphicLayers(CropGraphic*, const PackedArray&, CropModel*);
void SetTreeAGrowthStage(CropGraphic*, int stage);
void SetTreeBGrowthStage(CropGraphic*, int stage);
void UpdateTreeALayers(CropGraphic*, const PackedArray&);
void UpdateTreeBLayers(CropGraphic*, const PackedArray&);
}

#endif
