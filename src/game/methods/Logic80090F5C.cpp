#include "game/Camera.h"
#include "game/CropItem.h"
#include "game/CropModels.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/Memory.h"
#include "game/Random.h"
#include "game/RareEffect.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "game/Scene.h"
#include "sdk/crop_field.h"
#else
struct CropSave {
    u8 data[4];
    s16 seed;
    u8 field06;
    s8 field07;
    u8 data08[0x24 - 8];
    PriorityMask flags;

    bool Assign(u32 index, bool value) {
        flags[index].value = value;
        return flags[index].value != 0;
    }
};

struct CropField;
struct CropTile;
#endif
struct ItemGroups;

extern "C" {
extern void* gSaveGame;
extern ItemGroups* gItemGroups;
CropSave* GetSavedCropRecord(void*, u32);
void RegisterPositionedActor(ItemGroups*, CropTile*);
// Species returns an already sign-extended value.
CropItemShort GetCropSpecies(const CropItem&);
void RefillCropWater(CropSave*);
s32 SetCropPlotState(CropSave*, s32);
s32 SetPreviousCropPlotState(CropSave*, s32);
s32 GetCropMoistureLevel(CropSave*);
void AddCropFertilizer(CropSave*, s32);
bool IsCropCrowded(CropSave*);
void* PrepareFarmWorkSlot(void*, u32);
MtxPtr GetCameraView(Camera*);
void UpdateSeasonalCropDisplay(CropField*);
void CheckCropRowVisibility(CropField*, PackedArray*, PackedArray*, MtxPtr, f32, f32);
}

#ifndef AWL_HOST
struct CropLink {
    u32 field00;
    u32 id;
    u32 type;
    u32 flags;
};

struct CropGroup {
    CropGroup();
    s32 width, depth;
    u8 soil;
    CropTile* plots;
};

struct CropPlant;
struct LayerMask;
struct FruitMask;

extern "C" {
LayerMask* FillCropLayerMask(LayerMask*, u8);
FruitMask* FillCropFruitMask(FruitMask*, s32);
}

struct FieldMask : PackedBits {
    FieldMask(u32 size, u8* buffer) : PackedBits(size, buffer) {}

    PriorityBit operator[](u32 index);
};

struct LayerValues : FieldMask {
    LayerValues() : FieldMask(sizeof(storage), storage) {
        Clear();
    }

    u8 storage[2];
};

struct LayerMask : LayerValues {
    explicit LayerMask(bool value) {
        FillCropLayerMask(this, value);
    }
};

struct PackedPairs : PackedArray {
    PackedPairs(u32 size, u8* buffer) : PackedArray(2, size, buffer, 0) {}
};

struct FruitValues : PackedPairs {
    FruitValues() : PackedPairs(sizeof(storage), storage) {
        Clear();
    }

    u8 storage[8];
};

struct FruitMask : FruitValues {
    explicit FruitMask(s32 value) {
        FillCropFruitMask(this, value);
    }
};

struct PlantAction {
    void (CropPlant::*setItem)(const CropItem&);
    void (CropPlant::*setStage)(s32);
    u8 data18[0x30 - 0x18];
    void (CropPlant::*setLayers)(const PackedArray&);
    void (CropPlant::*setFruit)(const PackedArray&);
    u8 data48[0x54 - 0x48];
    void (CropPlant::*prepare)();
};

struct CropDrawable {
    virtual ~CropDrawable() {}

    virtual void Draw(MtxPtr view, const Vec* position) = 0;
    CropModels* models;
};

struct CropPlant : CropDrawable {
    CropPlant();
    virtual ~CropPlant();
    virtual void Draw(MtxPtr view, const Vec* position);
    u8 data08[0x80 - 8];
    LayerMask layers;
    FruitMask fruit;
    u8 dataBC[0xC4 - 0xBC];
    const PlantAction* action;
    RareEffect* effect;
    void* resource;
    u8 dataD0[0x180 - 0xD0];
};

struct CropGround : CropDrawable {
    CropGround();
    virtual ~CropGround();
    virtual void Draw(MtxPtr view, const Vec* position);
    u8 data08[3];
    u8 moisture;
    u8 edges;
};

struct CropLocation {
    u8 data00[0x1C];
    Vec position;
    u8 data28[0x40 - 0x28];
};

struct CropTile {
    CropTile();
    ~CropTile();
    u8 data00[0x14];
    CropLink* link;
    u8 data18[0x30 - 0x18];
    CropLocation location;
    CropGroup* group;
    u8 index;
    u8 groupIndex;
    s8 phase;
    u8 data77[0x8C - 0x77];
    PriorityMask flags;
    RareEffect* effect;
    CropPlant visual;
    CropGround ground;
    u8 data23C[0x2F0 - 0x23C];
    u32 cell;
    u8 data2F4[0x308 - 0x2F4];

    CropSave* Save() const {
        return GetSavedCropRecord(gSaveGame, index);
    }

    s32 State() const {
        return GetSavedCropRecord(gSaveGame, index)->field07;
    }

    bool IsReady() const {
        s32 state = State();
        if (state == 22) {
            return true;
        }
        if (state == 23) {
            return true;
        }
        if (state == 24) {
            return true;
        }
        if (state == 21 && !IsCropCrowded(Save())) {
            return true;
        }
        return false;
    }
};

#else
CropSave* CropActor::Save() const {
    return GetSavedCropRecord(gSaveGame, index);
}

s32 CropActor::State() const {
    return Save()->field07;
}

bool CropActor::IsReady() const {
    return (State() >= 22 && State() <= 24) || (State() == 21 && !IsCropCrowded(Save()));
}
#endif

struct CropAction {
    typedef void (CropTile::*Handler)(u32);
    void (CropTile::*enter)(bool);
    Handler begin;
    Handler tick;
    Handler end;
#ifdef AWL_HOST
    Handler actions[8][3];
#else
    u8 data30[0x150 - 0x30];
#endif
};

extern "C" const CropAction farmPlotStateTable[];

#ifndef AWL_HOST
struct CropPlotMask : FieldMask {
    CropPlotMask() : FieldMask(sizeof(storage), storage) {
        Clear();
    }

    u8 storage[27];
};

struct CropRowMask : FieldMask {
    CropRowMask();
    virtual ~CropRowMask();
    u8 storage[5];
};

struct CropSmallMask : FieldMask {
    CropSmallMask() : FieldMask(sizeof(storage), storage) {
        Clear();
    }

    u8 storage[1];
};

struct CropBuffer {
    CropBuffer();
    u8 data[0x20];
    virtual ~CropBuffer();
};

struct CropResources {
    virtual ~CropResources() {}

    u8 data[0x20];
    CropBuffer buffer;
    u8 data48[0x0C];
};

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

#endif

struct CropPlacement {
    Vec position;
    s32 fieldC;
};

// The origins are addressed from the start of this shared crop constant pool.
static const Vec defaultPosition = {};
static const CropPlacement initialLocation = {};
static const u32 seasonRates[4] = {10, 12, 10, 8};
static const u32 hourRates[4] = {8, 10, 12, 8};
static const s32 stageMessages[25] = {
    51, 39, 29, 30, 31, 32, 33, 34, 35, 35, 36, 37, 30,
    31, 32, 33, 34, 35, 37, 30, 31, 38, 38, 41, 41,
};
static const s16 labelGroups[25] = {
    -1, 19, 19, 20, 20, 20, 20, 20, 20, 20, 20, 20, 21,
    21, 21, 21, 21, 21, 21, 22, 22, 22, 22, 22, 22,
};
static const s16 labelIndices[25] = {
    -1, 19, 20, 22, 23, 24, 25, 26, 27, 28, 30, 31, 32,
    33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 44, 44,
};
static const Vec defaultRotation = {};
static const Vec firstFieldOrigin = {172.0f, 12.5f, 112.0f};
static const Vec secondFieldOrigin = {193.0f, 12.5f, 112.0f};
static const Vec thirdFieldOrigin = {217.0f, 14.0f, 114.0f};

static char farmSource[] = "ObjectFarm.cpp";
static s16 displaySeeds[4][4] = {
    {347, 335, 371, 359},
    {299, 323, 335, 347},
    {287, 299, 323, 311},
    {287, 323, 359, 335},
};

struct OcclusionManager;

extern "C" {
#ifndef AWL_HOST
extern void* gSceneController;
#endif
extern OcclusionManager* gOcclusionManager;
void ReleaseCropField(CropField*);
void RegisterCropTiles(CropField*);
void InitializeCropGroup(CropField*, s32, Vec, s32, s32, u8, CropTile*);
void InitializeCropDisplayModels(CropField*);
void UpdateCropDisplayRowVisibility(CropField*);
void UpdateSmallCropDisplayVisibility(CropField*);
void DrawCropDisplayRows(CropField*);
void DrawSmallCropDisplay(CropField*);
void DrawCropTileOutline(const Vec*, MtxPtr);
bool HasVisibleFarmTiles(PackedArray*);
bool HasVisibleCropRowPlots(PackedArray*);
bool HasVisibleSmallCropPlots(PackedArray*);
void PreparePlotGraphicDraw(CropGround*);
void BeginShadowShader(u32);
void EndShadowShader();
void InitializeFarmWorkPool(void*, CropModels*, u32);
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
bool IsVisibilityCellVisible(OcclusionManager*, u32, f32);
void ResetPlotGraphic(CropGround*);
#ifndef AWL_HOST
void ReleaseRingBufferStorage(CropBuffer*);
#endif
void RegisterScheduledTask(TaskManager*, ScheduledTask*, u32);
}

inline TaskLinks::~TaskLinks() {}

inline CropModels::~CropModels() {
    Release();
}

#ifndef AWL_HOST
inline CropGround::~CropGround() {
    ResetPlotGraphic(this);
}

inline CropBuffer::~CropBuffer() {
    ReleaseRingBufferStorage(this);
}
#endif

#ifdef AWL_HOST
CropField::CropField()
    : Singleton<CropField, &gCropField>(this), groups(NULL), tiles(NULL), models(), resources() {
#else
CropField::CropField() : Singleton<CropField, &gCropField>(this), groups(NULL), tiles(NULL) {
#endif
    RegisterScheduledTask(gTasks, this, 0x7001);
    effects = new (farmSource, 1209) RareEffectManager;
}

CropField::~CropField() {
    delete effects;
}

#ifdef AWL_HOST
extern "C" void AwlCreateCropField(const char* source, int line) {
    new (source, line) CropField;
}
#endif

extern "C" void InitializeCropField(CropField* self) {
    if (self->Ready()) {
        ReleaseCropField(self);
    }
    self->groups = new (farmSource, 1232) CropGroup[3];
    self->tiles = new (farmSource, 1233) CropTile[CropField::Count];
    self->models.Load();
    InitializeFarmWorkPool(&self->resources, &self->models, 214);
    self->effects->Initialize(&self->models);
    RegisterCropTiles(self);
    InitializeCropGroup(self, 0, firstFieldOrigin, 7, 5, 1, self->tiles);
    InitializeCropGroup(self, 1, secondFieldOrigin, 5, 7, 2, self->tiles + 35);
    InitializeCropGroup(self, 2, thirdFieldOrigin, 10, 14, 4, self->tiles + 70);
    InitializeCropDisplayModels(self);
}

static inline const Vec* DrawTile(CropTile* tile, MtxPtr view, const PriorityBit& active) {
    bool highlight = active.value != 0;
    if (highlight) {
        BeginShadowShader(0);
    }
#ifdef AWL_HOST
    Vec pos = tile->position;
#else
    Vec pos = tile->location.position;
#endif
    pos.x -= 0.5f;
    pos.z -= 0.5f;
    PreparePlotGraphicDraw(&tile->ground);
#ifdef AWL_HOST
    tile->ground.Draw(view, pos);
#else
    tile->ground.Draw(view, &pos);
#endif
    if (highlight) {
        BeginShadowShader(1);
    }
#ifdef AWL_HOST
    (tile->visual.*tile->visual.handlers->update)();
    const Vec* point = &tile->position;
    tile->visual.Draw(view, *point);
#else
    (tile->visual.*tile->visual.action->prepare)();
    const Vec* point = &tile->location.position;
    tile->visual.Draw(view, point);
#endif
    if (highlight) {
        EndShadowShader();
    }
    return point;
}

s32 CropField::Draw(u32) {
    if (Ready() && HasVisibleFarmTiles(&visible)) {
        MtxPtr view = GetCameraView(gCamera);
        for (u32 i = 0; i < CropField::Count; ++i) {
            if (visible[i].value != 0) {
                CropTile* tile = &tiles[i];
                const Vec* point = DrawTile(tile, view, active[i]);
                if (tile->flags[2].value != 0) {
                    DrawCropTileOutline(point, view);
                    tile->flags[2].value = 0;
                }
            }
        }
    }
    DrawCropDisplayRows(this);
    DrawSmallCropDisplay(this);
    return 0;
}

static inline void ResetCrop(CropSave* tile) {
    SetCropPlotState(tile, 1);
    tile->Assign(1, true);
}

extern "C" void ResetCropFieldRecords(CropField*, u32 mode) {
    if (mode == 0) {
        void* save = gSaveGame;
        for (u32 i = 0; i < CropField::Count; ++i) {
            CropSave* tile = GetSavedCropRecord(save, i);
            ResetCrop(tile);
        }
    } else {
        u32 i;
        void* save = gSaveGame;
        for (i = 0; i < CropField::Count; ++i) {
            CropSave* tile = GetSavedCropRecord(save, i);
            if (tile->field07 == 0) {
                ResetCrop(tile);
            }
        }
    }
}

static inline bool IsRare(s32 id) {
    return GetCropSpecies(CropItem(id)) == 55;
}

static inline void TickTile(CropTile* tile, u32 events) {
    CropSave* save = tile->Save();
    if (events & 0x40) {
        RefillCropWater(save);
    }
    if (!tile->phase && !(events & 0x800)) {
        s32 index = GetSavedCropRecord(gSaveGame, tile->index)->field07;
        (tile->*farmPlotStateTable[index].tick)(events);
    }
#ifdef AWL_HOST
    tile->ground.color = GetCropMoistureLevel(save);
#else
    tile->ground.moisture = GetCropMoistureLevel(save);
#endif
    if (tile->effect && IsRare(save->seed)) {
        u32 hour = gClock->Hour();
        if (hour >= 6 && hour <= 18 && (events & 4) && NextRandom() % 100 < 1) {
            tile->effect->Trigger();
            AddCropFertilizer(save, 3);
        }
    }
}

s32 CropField::BeginUpdate(u32 events) {
    if (Ready()) {
        for (u32 i = 0; i < CropField::Count; ++i) {
            TickTile(&tiles[i], events);
        }
        gTasks->UpdateQueue::Register(this, 0x1019);
    }
    return 0;
}

static inline void BeginTile(CropTile* tile, u32 events) {
    if (!tile->phase && !(events & 0x800)) {
        s32 index = GetSavedCropRecord(gSaveGame, tile->index)->field07;
        (tile->*farmPlotStateTable[index].begin)(events);
    }
}

s32 CropField::Tick(u32 events) {
    if (events & 0x10) {
        UpdateSeasonalCropDisplay(this);
    }
    if (Ready()) {
        for (u32 i = 0; i < CropField::Count; ++i) {
            BeginTile(&tiles[i], events);
        }
    }
    return 0;
}

static inline void EndTile(CropTile* tile, u32 events) {
    s32 index = GetSavedCropRecord(gSaveGame, tile->index)->field07;
    (tile->*farmPlotStateTable[index].end)(events);
}

s32 CropField::EndUpdate(u32 events) {
    if (Ready()) {
        for (u32 i = 0; i < CropField::Count; ++i) {
            EndTile(&tiles[i], events);
        }
    }
    return 0;
}

extern "C" void RegisterCropTiles(CropField* self) {
    ItemGroups* items = gItemGroups;
    for (u32 i = 0; i < CropField::Count; ++i) {
        CropTile* tile = &self->tiles[i];
#ifdef AWL_HOST
        tile->id = 0x1A5 + i;
        tile->type = 3;
        tile->group = 0;
#else
        tile->link->id = 0x1A5 + i;
        tile->link->type = 3;
        tile->link->flags = 0;
#endif
        tile->index = i;
        RegisterPositionedActor(items, tile);
        tile->visual.models = &self->models;
#ifdef AWL_HOST
        tile->visual.memory = PrepareFarmWorkSlot(&self->resources, i);
#else
        tile->visual.resource = PrepareFarmWorkSlot(&self->resources, i);
#endif
        tile->ground.models = &self->models;
    }
}

extern "C" void ClearTreeFromPlot(CropField* self, u32 i) {
    if (self->Ready()) {
        CropTile* tile = &self->tiles[i];
        if (tile->IsReady()) {
            s32 state = tile->State();
            SetPreviousCropPlotState(tile->Save(), state);
            s32 next = SetCropPlotState(tile->Save(), 2);
            (tile->*farmPlotStateTable[next].enter)(false);
        }
    }
}

extern "C" void UpdateCropDisplayRowVisibility(CropField* self) {
    self->visibleRows[0].Clear();
    self->visibleRows[1].Clear();
    self->visibleRows[2].Clear();
    self->activeRows[0].Clear();
    self->activeRows[1].Clear();
    self->activeRows[2].Clear();
    MtxPtr view = GetCameraView(gCamera);
    CheckCropRowVisibility(self, &self->visibleRows[0], &self->activeRows[0], view, 171.0f, 12.0f);
    CheckCropRowVisibility(self, &self->visibleRows[1], &self->activeRows[1], view, 163.0f, 11.5f);
    CheckCropRowVisibility(self, &self->visibleRows[2], &self->activeRows[2], view, 155.0f, 11.0f);
}

enum Soil { Poor, Standard, Fertile };

struct PlantStage {
    s8 stage;
    s8 value;
};

static const PlantStage plantStages[2][10] = {
    {{0, 0}, {1, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {4, 0}, {5, 1}, {5, 2}, {6, 2}},
    {{0, 0}, {1, 0}, {1, 0}, {2, 0}, {3, 0}, {3, 0}, {4, 0}, {4, 0}, {5, 0}, {5, 0}},
};

extern "C" {
void ResetCropGraphic(CropPlant*);
void InitializeCropGraphic(CropPlant*, const Vec&, const CropItem&, s32, s32, s32, const PackedArray&,
                 const PackedArray&, u8, f32);
void ConfigurePlotGraphic(CropGround*, Soil, s32, s32, s32);
}

#ifdef AWL_HOST
extern "C" void ReleaseFarmWorkPool(void*);
extern "C" void ResetCropDisplayPlants(CropField*);

// On the host both the field offsets and array cookies depend on pointer size.
extern "C" void ReleaseNativeCropField(CropField* self) {
    ResetCropDisplayPlants(self);
    if (self->Ready()) {
        // Animated plots return their vertex buffers during destruction.
        delete[] self->tiles;
        self->tiles = NULL;
        delete[] self->groups;
        self->groups = NULL;
        self->effects->Shutdown();
        ReleaseFarmWorkPool(&self->resources);
        self->models.Release();
    }
}
#endif

extern "C" void InitializeCropDisplayModels(CropField* self) {
    for (int i = 0; i < 4; ++i) {
        CropPlant* plant = &self->plants[i];
        plant->models = &self->models;
#ifdef AWL_HOST
        plant->memory = PrepareFarmWorkSlot(&self->resources, CropField::Count + i);
#else
        plant->resource = PrepareFarmWorkSlot(&self->resources, CropField::Count + i);
#endif
        InitializeCropGraphic(plant, origin, CropItem(0), 0, 0, 0, LayerMask(false), FruitMask(0), true,
                    0.0f);
    }
    self->ground.models = &self->models;
    ConfigurePlotGraphic(&self->ground, Standard, 2, 0, 0);
    UpdateSeasonalCropDisplay(self);
}

extern "C" void UpdateSeasonalCropDisplay(CropField* self) {
    GameTime* clock = gClock;
    for (int i = 0; i < 4; ++i) {
        CropItem item(displaySeeds[i][clock->Season()]);
        int kind = item.Kind() == 1 ? 1 : 0;
        const PlantStage& entry = plantStages[kind][clock->Day()];
        int stage = entry.stage;
        int value = entry.value;
        CropPlant* plant = &self->plants[i];
        ResetCropGraphic(plant);
        if (stage != 0) {
#ifdef AWL_HOST
            (plant->*plant->handlers->setCrop)(item);
            (plant->*plant->handlers->setStage)(stage);
            if (stage == 4) {
                (plant->*plant->handlers->setLayers)(LayerMask(true));
            } else {
                (plant->*plant->handlers->setFruit)(FruitMask(value));
            }
#else
            (plant->*plant->action->setItem)(item);
            (plant->*plant->action->setStage)(stage);
            if (stage == 4) {
                (plant->*plant->action->setLayers)(LayerMask(true));
            } else {
                (plant->*plant->action->setFruit)(FruitMask(value));
            }
#endif
        }
    }
}

extern "C" {
#ifndef AWL_HOST
bool SetActorLocation(CropLocation*, u32, const Vec&);
#endif
bool IsCropWilting(CropSave*);
bool HasUnsuitableCropConditions(CropSave*);
void SetPlotGraphicEdges(CropGround*, bool, bool, bool, bool);
u32 GetWorldVisibilityCell(OcclusionManager*, const Vec&);
}

static inline Vec PlotCorner(const Vec& start, s32 x, s32 z) {
    Vec position = {0.0f, 0.0f, 0.0f};
    position.x = start.x + x;
    position.y = start.y;
    position.z = start.z + z;
    return position;
}

static inline Vec PlotCenter(const Vec& corner) {
    Vec position = {0.0f, 0.0f, 0.0f};
    position.x = 0.5f + corner.x;
    position.y = corner.y;
    position.z = 0.5f + corner.z;
    return position;
}

static inline s32 PlantState(CropSave* save) {
    if (IsCropCrowded(save) || HasUnsuitableCropConditions(save)) {
        return 3;
    }
    if (IsCropWilting(save)) {
        return 2;
    }
    return 0;
}

extern "C" void InitializeCropGroup(CropField* self, s32 index, Vec start, s32 width, s32 depth, u8 soil,
                            CropTile* plots) {
    s32 z, x;
    CropGroup* group = &self->groups[index];
    group->width = width;
    group->depth = depth;
    group->soil = soil;
    group->plots = plots;
    for (s32 i = 0; i < width * depth; ++i) {
        CropTile* tile = &plots[i];
        CropSave* save = tile->Save();
        x = i / depth;
        z = i % depth;
        Vec corner = PlotCorner(start, x, z);
        Vec center = PlotCenter(corner);
        f32 angle = index == 2 ? -90.0f : 0.0f;
#ifdef AWL_HOST
        tile->SetLocation(2, &center);
        tile->field75 = i;
        tile->plot = group;
#else
        SetActorLocation(&tile->location, 2, center);
        tile->groupIndex = i;
        tile->group = group;
#endif
        ConfigurePlotGraphic(&tile->ground, soil == 1 ? Poor : soil == 2 ? Standard : Fertile, 0, 0, 0);
        SetPlotGraphicEdges(&tile->ground, i / depth == 0, i / depth == width - 1, i % depth == 0,
                    i % depth == depth - 1);
        CropItem item(save->seed);
        tile->effect =
            new (farmSource, 1697) RareEffect(self->effects, center, index == 2 ? 1 : 0);
        tile->visual.effect = tile->effect;
        InitializeCropGraphic(&tile->visual, center, item, 0, PlantState(save), 0, LayerMask(false),
                    FruitMask(0), true, angle);
        s32 state = save->field07;
        s32 previous = GetSavedCropRecord(gSaveGame, tile->index)->field07;
        SetPreviousCropPlotState(tile->Save(), previous);
        s32 next = SetCropPlotState(tile->Save(), state);
        (tile->*farmPlotStateTable[next].enter)(true);
        tile->cell = GetWorldVisibilityCell(gOcclusionManager, center);
    }
}

struct OcclusionManager {
    static OcclusionManager* Get() { return gOcclusionManager; }
    bool Check(const Bounds& bounds, const CropTile* tile, f32 height) {
        return AreBoundsInFrustum(this, &bounds) && IsVisibilityCellVisible(this, tile->cell, height);
    }
    bool CheckSphere(const Bounds& bounds) {
        return IsSphereInShadowView(this, &bounds.center, bounds.radius);
    }
};

s32 CropField::LateUpdate(u32) {
#ifdef AWL_HOST
    if (gSceneController->currentScene == 4) {
#else
    if (Field<s32>(gSceneController, 0x5C) == 4) {
#endif
        GetCameraView(gCamera);
        visible.Clear();
        active.Clear();
        if (Ready()) {
            for (u32 i = 0; i < CropField::Count; ++i) {
                CropTile* tile = &tiles[i];
                bool large = tile->IsReady();
#ifdef AWL_HOST
                Vec pos = tile->position;
#else
                Vec pos = tile->location.position;
#endif
                f32 radius = large ? 2.0f : 1.0f;
                f32 height = large ? 4.0f : 2.0f;
                Bounds bounds(pos.x - radius, pos.y, pos.z - radius, pos.x + radius,
                              pos.y + height, pos.z + radius);
                OcclusionManager* manager = OcclusionManager::Get();
                visible[i].value =
                    (manager->Check(bounds, tile, height) && tile->State() != 0) ? 1 : 0;
                bool show = visible[i].value != 0;
                if (show) {
                    active[i].value = manager->CheckSphere(bounds) ? 1 : 0;
                }
            }
        }
        UpdateCropDisplayRowVisibility(this);
        UpdateSmallCropDisplayVisibility(this);
        if (HasVisibleFarmTiles(&visible) || HasVisibleCropRowPlots(&visibleRows[0]) ||
            HasVisibleCropRowPlots(&visibleRows[1]) || HasVisibleCropRowPlots(&visibleRows[2]) ||
            HasVisibleSmallCropPlots(&visibleSmall)) {
            gTasks->DrawQueue::Register(this, 0x200E);
        }
    }
    return 0;
}
