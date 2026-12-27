#include "game/CropGraphic.h"
#include "game/CropModels.h"
#include "game/Directions.h"
#include "game/FileBuffer.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/PackedArray.h"
#include "game/Random.h"
#include "game/RareEffect.h"
#include "game/ResourceArchive.h"
#include "game/Storage.h"
#include "game/TextureBlocks.h"

static const CropFiles foliagePaths[] = {
    {"toma.act", "toma.gpl", "toma.anm.arc", "toma_h.gpl", "toma.tpl", "toma_h.tpl"},
    {"sui.act", "sui.gpl", "sui.anm.arc", "sui_h.gpl", "sui.tpl", "sui_h.tpl"},
    {"ichi.act", "ichi.gpl", "ichi.anm.arc", "ichi_h.gpl", "ichi.tpl", "ichi_h.tpl"},
    {"mero.act", "mero.gpl", "mero.anm.arc", "mero_h.gpl", "mero.tpl", "mero_h.tpl"},
    {"tin2.act", "tin2.gpl", "tin2.anm.arc", "tin2_h.gpl", "tin2.tpl", "tin2_h.tpl"},
    {"tin4.act", "tin4.gpl", "tin4.anm.arc", "tin4_h.gpl", "tin4.tpl", "tin4_h.tpl"},
    {"tin11.act", "tin11.gpl", "tin11.anm.arc", "tin11_h.gpl", "tin11.tpl", "tin11_h.tpl"},
    {"tin19.act", "tin19.gpl", "tin19.anm.arc", "tin19_h.gpl", "tin19.tpl", "tin19_h.tpl"},
};

static const CropFiles rootPaths[] = {
    {"kabu.act", "kabu.gpl", "kabu.anm.arc", "kabu_h.gpl", "kabu.tpl", "kabu_h.tpl"},
    {"jaga.act", "jaga.gpl", "jaga.anm.arc", "jaga_h.gpl", "jaga.tpl", "jaga_h.tpl"},
    {"ninzi.act", "ninzi.gpl", "ninzi.anm.arc", "ninzi_h.gpl", "ninzi.tpl", "ninzi_h.tpl"},
    {"satsuma.act", "satsuma.gpl", "satsuma.anm.arc", "satsuma_h.gpl", "satsuma.tpl", "satsuma_h.tpl"},
    {"tin7.act", "tin7.gpl", "tin7.anm.arc", "tin7_h.gpl", "tin7.tpl", "tin7_h.tpl"},
    {"tin15.act", "tin15.gpl", "tin15.anm.arc", "tin15_h.gpl", "tin15.tpl", "tin15_h.tpl"},
    {"tin16.act", "tin16.gpl", "tin16.anm.arc", "tin16_h.gpl", "tin16.tpl", "tin16_h.tpl"},
    {"tin24.act", "tin24.gpl", "tin24.anm.arc", "tin24_h.gpl", "tin24.tpl", "tin24_h.tpl"},
};

static const char* const treePaths[] = {
    "kajyu_bud.act", "kajyu_a.act", "kajyu_b.act",
    "kajyu_bud.gpl", "kajyu_a.gpl", "kajyu_b.gpl", "kajyu_h_a.gpl", "kajyu_h_b.gpl",
    "kajyu.tpl", "kajyu_leaf.tpl", "kajyu_h_a.tpl", "kajyu_h_b.tpl",
};
static const char* const fieldPaths[] = {"farm.gpl", "farm.tpl"};
static char graphicsFile[] = "ObjectFarmGraphics.cpp";

// Inferred from the zero vectors next to the same texture descriptors in the other crop pools.
static const Vec defaultPosition = {};

CropModels::~CropModels() {
    Release();
}

inline void CropModel::Load(const CropFiles& files, u32 count) {
    LoadSkeleton(&skeleton, files.skeleton);
    LoadTexturedGpl(&geometry, files.geometry);
    LoadAnimation(&animation, files.animation);
    LoadGpl(&alternate, files.alternate);
    LoadTexturePalette(&palette, files.palette);
    LoadTexturePalette(&alternatePalette, files.alternatePalette);
    u32 bytes = geometry->SkinBytes();
    // Cache the last frame of every growth stage. Negative playback
    // makes Rewind select the end of the clip.
    poses = new (graphicsFile, 133) u8*[count];
    storage = new (graphicsFile, 134) u8[count * bytes];
    ActorModel* actor;
    CreateModel(&actor, skeleton, geometry, 0);
    for (u32 i = 0; i < count; ++i) {
        poses[i] = storage + bytes * i;
        actor->CopyVertices(poses[i]);
        actor->SetAnimation(animation, 0, i, 0.0f);
        actor->SetRate(-1.0f);
        actor->Rewind();
        actor->SetVertices(poses[i]);
        actor->Update();
    }
    ReleaseModel(&actor);
}

inline void CropModel::Release() {
    CloseSkeleton(&skeleton);
    CloseGpl(&geometry);
    CloseAnimation(&animation);
    CloseGpl(&alternate);
    CloseTexturePalette(&palette);
    CloseTexturePalette(&alternatePalette);
    delete[] poses;
    poses = 0;
    delete[] storage;
    storage = 0;
}

inline void TreeModels::Load() {
    for (int i = 0; i < 3; ++i) {
        LoadSkeleton(&trees[i], treePaths[i]);
    }
    for (int i = 0; i < 5; ++i) {
        LoadGpl(&treeGeometry[i], treePaths[i + 3]);
    }
    for (int i = 0; i < 4; ++i) {
        LoadTexturePalette(&treePalettes[i], treePaths[i + 8]);
    }
}

inline void TreeModels::Release() {
    for (int i = 0; i < 3; ++i) {
        CloseSkeleton(&trees[i]);
    }
    for (int i = 0; i < 5; ++i) {
        CloseGpl(&treeGeometry[i]);
    }
    for (int i = 0; i < 4; ++i) {
        CloseTexturePalette(&treePalettes[i]);
    }
}

inline void CropModels::Plots::Load() {
    LoadGpl(&field, fieldPaths[0]);
    LoadTexturePalette(&fieldPalette, fieldPaths[1]);
    for (int i = 0; i < 7; ++i) {
        PlaceDisplayObjectWithTextures(&fieldParts[i], field, i, 2, 0);
    }
}

void CropModels::Load() {
    for (int i = 0; i < 8; ++i) {
        foliage[i].Load(foliagePaths[i], 8);
    }
    for (int i = 0; i < 8; ++i) {
        roots[i].Load(rootPaths[i], 6);
    }
    treeModels.Load();
    plots.Load();
}

inline void CropModels::Plots::Release() {
    for (int i = 0; i < 7; ++i) {
        ReleaseDisplayObject(&fieldParts[i]);
    }
    CloseGpl(&field);
    CloseTexturePalette(&fieldPalette);
}

void CropModels::Release() {
    for (int i = 0; i < 8; ++i) {
        foliage[i].Release();
    }
    for (int i = 0; i < 8; ++i) {
        roots[i].Release();
    }
    treeModels.Release();
    plots.Release();
}

namespace {
struct MaxModelSize {
    u32 bytes;

    MaxModelSize() : bytes(0) {}

    void Include(u32 size) {
        if (size > bytes) bytes = size;
    }
};
}

u32 CropModels::ActorBytes() {
    MaxModelSize max;
    for (int i = 0; i < 8; ++i) {
        max.Include(ModelBytes(foliage[i].skeleton, foliage[i].geometry));
    }
    for (int i = 0; i < 8; ++i) {
        max.Include(ModelBytes(roots[i].skeleton, roots[i].geometry));
    }
    return max.bytes;
}

u32 CropModels::VertexBytes() {
    MaxModelSize max;
    for (int i = 0; i < 8; ++i) {
        max.Include(foliage[i].geometry->SkinBytes());
    }
    for (int i = 0; i < 8; ++i) {
        max.Include(roots[i].geometry->SkinBytes());
    }
    return max.bytes;
}

static inline u32 MaxTreeModelBytes(const TreeModels& models) {
    MaxModelSize max;
    for (int i = 0; i < 3; ++i) {
        max.Include(ModelBytes(models.trees[i], 0));
    }
    return max.bytes;
}

u32 CropModels::TreeBytes() {
    MaxModelSize max;
    max.Include(MaxTreeModelBytes(treeModels));
    return max.bytes;
}

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef CropSlot FruitSlot;
typedef CropSave FruitTree;
#else
struct FruitSlot {
    s8 type;
    s8 location;
    u16 age;
    u32 data04;
};

struct FruitTree {
    u8 data00[4];
    s16 seed;
    u8 data06[0x56];
    FruitSlot slots[32];
};
#endif

extern "C" {
Quantity GetFruitMaskEntry(PackedArray*, u32);
// These accessors return sign-extended IDs in r3. The crop renderer consumes the full word.
CropItemShort GetCropProduceId(const CropItem&);
CropItemShort GetCropSpecies(const CropItem*);
PriorityBit GetPriorityMaskBit(PackedArray*, u32);
Vec GetTreeFruitDropPosition(CropGraphic*, s32);
}

inline LayerValues::~LayerValues() {}
inline LayerMask::~LayerMask() {}

extern "C" {
FruitMask BuildTreeFruitMask(const FruitTree* tree) {
    FruitMask values(0);
    for (u32 i = 0; i < 32; ++i) {
        const FruitSlot& fruit = tree->slots[i];
        switch (fruit.type) {
        case 3:
            GetFruitMaskEntry(&values, fruit.location) = 1;
            break;
        case 4:
        case 5:
            GetFruitMaskEntry(&values, fruit.location) = 2;
            break;
        default:
            GetFruitMaskEntry(&values, fruit.location) = 0;
            break;
        }
    }
    return values;
}

#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gMapItemObjects;
extern void* gSoundManager;
extern s32 lbl_80346F20, lbl_80346F24, lbl_80346F28;
bool HasFreeMapItemSlot(void*);
void SpawnTimedMapItem(void*, s32, s32, const Vec&, const Vec&, const GameTime&);

void DropReadyTreeFruit(FruitTree* tree, CropGraphic* graphic) {
#ifdef AWL_HOST
    void* fruitStorage = &gSaveGame->mapItems;
#else
    void* fruitStorage = gSaveGame + 0x27e58;
#endif
    void* drops = gMapItemObjects;
    for (u32 i = 0; i < 32; ++i) {
        FruitSlot& fruit = tree->slots[i];
        if (fruit.type == 5 && HasFreeMapItemSlot(fruitStorage)) {
            Mtx rotation;
            Vec direction;
            s32 angle = NextRandom() % (lbl_80346F20 + 1);
            PSMTXRotRad(rotation, 'y', 0.017453292f * angle);
            PSMTXMultVec(rotation, &unitZ, &direction);
            GameTime time = *gClock;
            s32 minimum = lbl_80346F24;
            time.AddMinutes(minimum + NextRandom() % (lbl_80346F28 - minimum + 1));
            s32 seed = tree->seed;
            SpawnTimedMapItem(drops, GetCropProduceId(CropItem(seed)), 1, GetTreeFruitDropPosition(graphic, fruit.location),
                        direction, time);
            fruit.type = 0;
            fruit.age = 0;
        }
    }
}

void RollTreeFruitDrops(FruitTree* tree, u8 chance) {
    for (u32 i = 0; i < 32; ++i) {
        FruitSlot& fruit = tree->slots[i];
        if (chance > NextRandom() % 100 && fruit.type == 4) {
            fruit.type = 5;
            fruit.age = 0;
        }
    }
}
}

inline void LayerMask::Fill(u8 value) {
    for (int i = 0; i < 10; ++i) {
        GetPriorityMaskBit(this, i).value = value ? 1 : 0;
    }
}

extern "C" LayerMask* FillCropLayerMask(LayerMask* self, u8 value) {
    self->Fill(value);
    return self;
}

inline void FruitMask::Fill(s32 value) {
    for (int i = 0; i < 32; ++i) {
        GetFruitMaskEntry(this, i).value = value;
    }
}

extern "C" FruitMask* FillCropFruitMask(FruitMask* self, s32 value) {
    self->Fill(value);
    return self;
}

inline GraphicsBase::~GraphicsBase() {}

extern CropHandlers cropMethods[5];

union PackedColor {
    u32 packed;
    GXColor color;
};

#ifdef AWL_HOST
// CropAppearance stores numeric 0xRRGGBBAA words, independent of host byte order.
static inline GXColor CropTint(u32 value) {
    GXColor tint = {u8(value >> 24), u8(value >> 16), u8(value >> 8), u8(value)};
    return tint;
}
#endif

struct ItemModel {
    explicit ItemModel(s32 id) : info(itemTable) {
        info = &itemTable[id];
    }

    const ItemInfo* info;
};

extern "C" {
void PSMTXTrans(Mtx, f32, f32, f32);
extern const u8 lbl_8024FFF4[10];
extern const u8 lbl_80250000[32];
extern const f32 lbl_80250020[3];
extern const u32 lbl_8025002C[3];
void PlaceItemModel(GplInstance**, void*);
void SetItemSymbolModel(ItemModel*, GplInstance**);
f32 GetItemSymbolHeight(ItemModel*);
void PlaySoundEffect(void*, s32, s32);
Sway* SetWindSwayMode(Sway*, Sway::Mode);
void SetWindSwayAngle(Sway*, f32);
Sway* AdvanceWindSwayFrame(Sway*);
void ApplyWindSway(Sway*, const Mtx, Mtx);
void* GetFarmWorkDisplayStorage(void*, int, int);
void AcquireFarmWorkVertexBuffer(void*, void**, int);
void ReleaseFarmWorkVertexBuffer(void*, void**);
void SetActorModelFirstObject(ActorModel*, GplInstance*, u32);
void ClearActorModelFirstObject(ActorModel*, u32);
}

static inline int FruitState(const PackedArray& values) {
    int state = 2;
    for (int i = 0; i < 32; ++i) {
        if (state != static_cast<int>(values.Get(i))) {
            state = values.Get(i);
        }
    }
    return state;
}

inline void CropGraphic::Draw(Mtx view, const Vec&) {
    (this->*handlers->draw)(view);
}

inline void CropGraphic::UpdateEffect() {
    if (effect) {
        int kind = FruitState(fruit);
        effect->Configure(GetCropSpecies(&crop), crop.Quality(), stage, kind);
    }
}

inline void CropGraphic::Reset() {
    crop = CropItem(0);
    stage = 0;
    state = 0;
    season = 0;
    animation = -1;
    stopped = false;
    handlers = &cropMethods[4];
    layers.Clear();
    fruit.Clear();
    UpdateEffect();
    ReleaseFarmWorkVertexBuffer(memory, &storage);
}

inline void CropGraphic::Advance() {
    ActorModel* actor = model;
    if (!stopped) {
        if (actor->Advance() && !(u8)actor->Looping()) {
            stopped = true;
            ReleaseFarmWorkVertexBuffer(memory, &storage);
        } else if (!storage) {
            AcquireFarmWorkVertexBuffer(memory, &storage, 0);
        }
        if (storage) {
            actor->SetVertices(storage);
            actor->Update();
        } else {
            actor->SetVertices(vertices);
            actor->UpdateRigid();
        }
    } else {
        bool applied = false;
        if (effect) {
            effect->BeginUpdate(0);
            applied = effect->Apply(actor);
        }
        if (!applied) {
            actor->SetVertices(vertices);
            actor->UpdateRigid();
        }
    }
}

inline void CropGraphic::Draw(const Mtx view) {
    ActorModel* actor = model;
    if (effect) {
        effect->BeforeDraw();
    }
    actor->Draw(view, 0);
    if (effect) {
        effect->AfterDraw();
    }
}

inline void CropGraphic::UpdateFruit(const PackedArray& values) {
    PlaceItemModel(fruitObjects, GetFarmWorkDisplayStorage(memory, 1, 2));
    ItemModel item(GetCropProduceId(crop));
    SetItemSymbolModel(&item, fruitObjects);
    for (int i = 0; i < 32; ++i) {
        switch ((s32)values.Get(i)) {
        case 1:
        case 2:
            model->SetObject(fruitObjects[0], lbl_80250000[i]);
            break;
        default:
            model->ClearObject(lbl_80250000[i]);
            break;
        }
    }
    fruit.Copy(values);
}

inline void CropGraphic::UpdateSway() {
    if (strength > 0.0f) {
        strength -= 0.0234;
        if (strength <= 0.1f) {
            strength = 0.0f;
        }
        sway.amplitude = strength / 3.0f;
        AdvanceWindSwayFrame(&sway);
        AnimationPose* pose = model->Pose();
        pose->flags = 0;
        pose->SetEuler(0.0f, yaw, 0.0f);
        pose->SetTranslation(position.x, position.y, position.z);
        Mtx matrix;
        PoseMatrix(pose, matrix);
        ApplyWindSway(&sway, matrix, matrix);
        pose->SetMatrix(matrix);
    }
}

inline void CropGraphic::UpdateLayers(const PackedArray& values, int index) {
    TreeModels& source = models->treeModels;
    PlaceDisplayObjectWithTextures(layerObjects, source.treeGeometry[index], 0, 2,
                                   GetFarmWorkDisplayStorage(memory, 1, 1));
    u16 texture = crop.Value0B(false);
    layerObjects[0]->SetTexture(0, source.treePalettes[index - 1]->Entry(texture));
    for (int i = 0; i < 10; ++i) {
        if (values.Get(i)) {
            model->SetObject(layerObjects[0], lbl_8024FFF4[i]);
        } else {
            model->ClearObject(lbl_8024FFF4[i]);
        }
    }
    layers.Copy(values);
}

CropHandlers cropMethods[] = {
    {&CropGraphic::SetFoliageCropItem, &CropGraphic::SetFoliageCropStage, &CropGraphic::SetFoliageCropCondition,
     &CropGraphic::IgnoreFoliageCropSeason, &CropGraphic::SetFoliageCropLayers, &CropGraphic::SetFoliageCropFruit,
     &CropGraphic::SetFoliageCropPose, &CropGraphic::AdvanceFoliageCrop, &CropGraphic::DrawFoliageCrop},
    {&CropGraphic::SetRootCropItem, &CropGraphic::SetRootCropStage, &CropGraphic::SetRootCropCondition,
     &CropGraphic::IgnoreRootCropSeason, &CropGraphic::SetRootCropLayers, &CropGraphic::SetRootCropFruit,
     &CropGraphic::SetRootCropPose, &CropGraphic::AdvanceRootCrop, &CropGraphic::DrawRootCrop},
    {&CropGraphic::SetTreeAItem, &CropGraphic::SetTreeAStage, &CropGraphic::SetTreeACondition,
     &CropGraphic::SetTreeASeason, &CropGraphic::SetTreeALayers, &CropGraphic::SetTreeAFruit,
     &CropGraphic::IgnoreTreeAPose, &CropGraphic::UpdateTreeASway, &CropGraphic::DrawTreeA},
    {&CropGraphic::SetTreeBItem, &CropGraphic::SetTreeBStage, &CropGraphic::SetTreeBCondition,
     &CropGraphic::SetTreeBSeason, &CropGraphic::SetTreeBLayers, &CropGraphic::SetTreeBFruit,
     &CropGraphic::IgnoreTreeBPose, &CropGraphic::UpdateTreeBSway, &CropGraphic::DrawTreeB},
    {&CropGraphic::SelectCropGraphicHandlers, &CropGraphic::IgnoreInactiveCropStage, &CropGraphic::IgnoreInactiveCropCondition,
     &CropGraphic::IgnoreInactiveCropSeason, &CropGraphic::IgnoreInactiveCropLayers, &CropGraphic::IgnoreInactiveCropFruit,
     &CropGraphic::IgnoreInactiveCropPose, &CropGraphic::SkipInactiveCropUpdate, &CropGraphic::SkipInactiveCropDraw},
};

static FileBuffer cropFile;
static ResourceArchive cropArchive;

extern "C" void ResetCropGraphic(CropGraphic*);

#ifndef AWL_HOST
inline
#endif
CropGraphic::~CropGraphic() {
    ResetCropGraphic(this);
}

CropGraphic::CropGraphic()
    : crop(0), stage(0), state(0), season(0), animation(-1), position(origin), pivot(origin),
      strength(0.0f), stopped(false), layers(LayerMask(0)), fruit(FruitMask(0)), model(NULL),
      object(NULL), handlers(&cropMethods[4]), effect(NULL), memory(NULL), storage(NULL) {
    for (int i = 0; i < 10; ++i) {
        layerObjects[i] = NULL;
    }
    for (int i = 0; i < 32; ++i) {
        fruitObjects[i] = NULL;
    }
}

extern "C" {
void ResetCropGraphic(CropGraphic* self) {
    self->Reset();
}

void InitializeCropGraphic(CropGraphic* self, const Vec& position, const CropItem& crop, s32 stage, s32 state,
                 s32 season, const PackedArray& layers, const PackedArray& fruit, u8 animate,
                 f32 yaw) {
    self->Reset();
    self->crop = crop;
    self->position.x = position.x;
    self->position.y = position.y;
    self->position.z = position.z;
    self->yaw = yaw;
    self->state = state;
    self->season = season;
    self->animation = -1;
    self->layers.Copy(layers);
    self->fruit.Copy(fruit);
    self->stopped = !animate;
    self->handlers = &cropMethods[GetCropHandlerIndex(&crop)];
    (self->*self->handlers->setStage)(stage);
}

Vec GetTreeFruitDropPosition(CropGraphic* self, s32 index) {
    if (!self->model) {
        return origin;
    }
    Mtx joint;
    self->model->JointMatrix(lbl_80250000[index], joint);
    Vec position;
    position.x = joint[0][3];
    position.y = joint[1][3];
    position.z = joint[2][3];
    ItemModel item(GetCropProduceId(self->crop));
    position.y -= GetItemSymbolHeight(&item);
    return position;
}

void StartTreeShake(CropGraphic* self, const Vec& position, s32 index) {
    self->pivot.x = position.x;
    self->pivot.y = position.y;
    self->pivot.z = position.z;
    self->strength = lbl_80250020[index];
    SetWindSwayMode(&self->sway, Sway::Periodic);
    self->sway.axis.x = self->pivot.x;
    self->sway.axis.y = self->pivot.y;
    self->sway.axis.z = self->pivot.z;
    SetWindSwayAngle(&self->sway, -1.0471976f);
    self->sway.period = 8;
    PlaySoundEffect(gSoundManager, 0xf7, 0);
}

bool IsTreeShakeFinished(const CropGraphic* self) {
    return self->strength <= 0.0f;
}
}

void CropGraphic::SetFoliageCropFruit(const PackedArray& values) {
    if (FruitState(values)) {
        {
            LayerMask empty(0);
            (this->*handlers->setLayers)(empty);
        }
        PlaceItemModel(fruitObjects, GetFarmWorkDisplayStorage(memory, 0, 0));
        PackedColor tint;
        ItemModel fruitModel(GetCropProduceId(crop));
        SetItemSymbolModel(&fruitModel, fruitObjects);
#ifdef AWL_HOST
        tint.color = CropTint(lbl_8025002C[FruitState(values)]);
#else
        tint.packed = lbl_8025002C[FruitState(values)];
#endif
        fruitObjects[0]->SetColor(tint.color);
        SetActorModelFirstObject(model, fruitObjects[0], 1);
        ItemModel item(GetCropProduceId(crop));
        Mtx correction;
        PSMTXTrans(correction, 0.0f, -GetItemSymbolHeight(&item), 0.0f);
        PSMTXScaleApply(correction, correction, 1.0f, 1.0f, 1.0f);
        model->CorrectFirst(correction, 1);
    } else {
        ClearActorModelFirstObject(model, 1);
    }
    fruit.Copy(values);
    if (effect) {
        int kind = FruitState(fruit);
        effect->Configure(GetCropSpecies(&crop), crop.Quality(), stage, kind);
    }
}

void CropGraphic::AdvanceFoliageCrop() {
    Advance();
}

void CropGraphic::DrawFoliageCrop(const Mtx view) {
    Draw(view);
}

void CropGraphic::SetRootCropFruit(const PackedArray& values) {
    ClearActorModelFirstObject(model, 1);
    fruit.Copy(values);
}

void CropGraphic::AdvanceRootCrop() {
    Advance();
}

void CropGraphic::DrawRootCrop(const Mtx view) {
    Draw(view);
}

extern "C" s32 GetRootCropAnimation(s32 stage, s32 state) {
    switch (stage) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
    case 5:
        return 3;
    }
    switch (state) {
    case 3:
        return 4;
    default:
        return 5;
    }
}

void CropGraphic::SetTreeAFruit(const PackedArray& values) {
    UpdateFruit(values);
}

extern "C" s32 AdjustTreeFruitJoint(u32 index, Mtx matrix, CropGraphic* self) {
    if (index < 11) {
        return 0;
    }
    s32 state = GetFruitMaskEntry(&self->fruit, index - 11).value;
    ItemModel item(GetCropProduceId(self->crop));
    Mtx correction;
    PSMTXTrans(correction, 0.0f, -GetItemSymbolHeight(&item), 0.0f);
    PSMTXScaleApply(correction, correction, state == 1 ? 0.7f : 1.0f, state == 1 ? 0.7f : 1.0f,
                    state == 1 ? 0.7f : 1.0f);
    PSMTXConcat(matrix, correction, matrix);
    return 1;
}

void CropGraphic::UpdateTreeASway() {
    UpdateSway();
}

void CropGraphic::SetTreeBFruit(const PackedArray& values) {
    UpdateFruit(values);
}

void CropGraphic::UpdateTreeBSway() {
    UpdateSway();
}

extern "C" {
void UpdateTreeBLayers(CropGraphic* self, const PackedArray& values) {
    self->UpdateLayers(values, 4);
}

void UpdateTreeALayers(CropGraphic* self, const PackedArray& values) {
    self->UpdateLayers(values, 3);
}

Quantity GetFruitMaskEntry(PackedArray* self, u32 index) {
    return Quantity((*self)[index]);
}
}

PlotGraphic::PlotGraphic() : soil(0), state(0), stage(0), color(0), edges(0) {}

extern "C" {
void ResetPlotGraphic(PlotGraphic*);
s32 GetPlotMeshIndex(s32, s32);
s32 GetPlotTextureIndex(s32, s32);
u32 GetPlotTint(s32);
}

PlotGraphic::~PlotGraphic() {
    ResetPlotGraphic(this);
}

void PlotGraphic::Draw(Mtx view, const Vec& position) {
    CropModels::Plots* plots = &models->plots;
    GplInstance* object = plots->fieldParts[GetPlotMeshIndex(state, stage)];
    object->SetTexture(0, plots->fieldPalette->Entry(GetPlotTextureIndex(soil, state)));
    object->SetTexture(1, plots->fieldPalette->Entry(12));
    f32 x = position.x - ((edges & 1) ? 0.05f : 0.001f);
    f32 endX = 1.0f + position.x + ((edges & 2) ? 0.05f : 0.001f);
    f32 z = position.z - ((edges & 4) ? 0.05f : 0.001f);
    f32 endZ = 1.0f + position.z + ((edges & 8) ? 0.05f : 0.001f);
    Mtx scale;
    PSMTXScale(scale, endX - x, 1.0f, endZ - z);
    PSMTXTransApply(scale, object->Matrix(), x, position.y, z);
    PackedColor tint;
#ifdef AWL_HOST
    tint.color = CropTint(GetPlotTint(color));
#else
    tint.packed = GetPlotTint(color);
#endif
    object->SetColor(tint.color);
    object->Draw(view, 0);
    object->ClearColor();
}
