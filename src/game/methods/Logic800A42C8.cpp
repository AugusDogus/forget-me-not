#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/FieldActor.inl"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/Random.h"
#include "game/State.h"
#include "game/Texture.h"
#include "game/states/GrassStates.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/grass.h"
typedef VisibilityObject FieldEffect;
typedef SaveGame GrassSave;
#endif

typedef GrassStates Owner;

StateEntry<GrassStates, 2> grassStatesTable0[] = {
    {&Owner::ApplyDailyGrassGrowth, {&Owner::HandleGrassPatchInteraction}},
    {&Owner::fn_800A44F8, {&Owner::FinishGrassCutting}},
    {&Owner::UpdateGrassGrazing, {&Owner::IgnoreGrassEventsWhileGrazed}},
    {&Owner::fn_800A4588, {&Owner::IgnoreGrassEventsInClearing}},
};

s32 (GrassStates::*grassStatesTable1[])() = {
    &Owner::ResetSpringGrassVariants,
    &Owner::fn_800A53B8,
    &Owner::UpdateFallGrassVariants,
    &Owner::UpdateWinterGrassVariants,
};

struct GrassFiles {
    char source[16];
    char model[12];
    char palette[12];
};

GrassFiles grassFiles = {"ObjectGrass.cpp", "grass.gpl", "grass.tpl"};

struct FieldManager;
struct ItemGroups;
#ifndef AWL_HOST
struct GrassRecord;
struct GrassSave;

struct CropActor : LinkedActor {
    CropActor();
    virtual ~CropActor();
};

struct FieldTimer : GameTime {
    virtual ~FieldTimer() {}

    virtual void Tick();
};

struct FieldEffect {
    FieldEffect();
    ~FieldEffect();
    u8 data[0x2C];
};

struct FieldMarker : CropActor {
    FieldMarker();
    virtual ~FieldMarker();
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
    GrassRecord* Record();
    s8 state;
    u8 phase;
    u16 index;
    FieldTimer time;
    FieldEffect effect;
};
#endif

struct GrassState {
    void (FieldMarker::*update)(u32);
    s32 (FieldMarker::*dispatch)(ItemMessage*);
};

#ifndef AWL_HOST
struct GrassBatch {
    GrassBatch();
    u32 count;
    u16* indices;

    u32 Count() const {
        return count;
    }
};

struct GrassDraw {
    GrassDraw();

    GrassDraw(s32 growth, s32 texture, u16 index)
        : growth(growth), texture(texture), index(index) {}

    s32 growth;
    s32 texture;
    u16 index;
};

struct GrassList {
    GrassList() : count(0) {}

    virtual ~GrassList() {}

    u32 count;
    GrassDraw entries[572];
};

#endif

struct GrassResources {
    // The callback tables and file names occupy one contiguous data pool.
    u8 handlers[0x120];
    char source[16];
    char model[12];
    char palette[12];
};

extern FieldManager* gFieldManager;
#ifndef AWL_HOST
extern GrassSave* gSaveGame;
#endif
extern ItemGroups* gItemGroups;
typedef Singleton<GrassSave, &gSaveGame> GrassSaveManager;

#ifndef AWL_HOST
struct FieldManager : TaskLinks, Singleton<FieldManager, &gFieldManager> {
    FieldManager();
    virtual ~FieldManager();
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);

    void Load();
    void Unload();
    void SetClearing();
    void ClearBatches();
    u8 FindPatch(Vec*, const Vec*, s32);

    FieldMarker* patches;
    GplResource* resource;
    TexturePalette* palette;
    GplInstance* objects[4];
    GrassBatch batches[4][2];
    u16 indices[572];

    void LoadModels() {
        for (u32 i = 0; i < 4; ++i) {
            PlaceDisplayObjectWithTextures(&objects[i], resource, i, 1, 0);
        }
    }
};

#endif

static const Vec fieldUp = {0.0f, 1.0f, 0.0f};

extern "C" {
double cos(double);
void PSMTXTrans(Mtx, f32, f32, f32);
extern GrassResources lbl_802B2AA8;
extern GrassState grassStates[];
extern void (FieldManager::*seasonHandlers[4])(u32);
extern s32 lbl_80346F48;
extern void* gOcclusionManager;
#ifndef AWL_HOST
extern void* gSceneController;
#endif
extern void* gEffectManager;
GrassRecord* GetGrassPatchRecord(GrassSave*, u32);
#ifndef AWL_HOST
void UnsetGameTime(void*);
void CopyCurrentGameTime(void*);
#endif
void SetActorLocation(ItemGroup59*, s32, Vec*);
void RegisterPositionedActor(ItemGroups*, FieldMarker*);
void ClearGrassDrawList(GrassList*);
void AppendGrassDraw(GrassList*, const GrassDraw&);
s32 GetGrassVariant(const void*);
void SetGrassVariant(GrassRecord*, s32);
s32 GetGrassGrowthStage(const void*);
s32 SetGrassGrowthStage(void*, s32);
void CreateWorldEffect(void*, s32, Vec*, const Vec*, const Vec*, Vec*, f32);
void RegisterScheduledTask(TaskManager*, FieldManager*, u32);
bool AreBoundsVisible(void*, const Bounds*);
void InitVisibilityObject(FieldEffect*, const Bounds*);
bool IsVisibilityObjectVisible(FieldEffect*);
}

FieldMarker::FieldMarker() : state(0), phase(0), index(0) {
    UnsetGameTime(&time);
    cosine = cos(3.1415927f);
}

void FieldMarker::GetTarget(TargetId* out) {
    GrassRecord* record = Record();
    s32 code;
    if (state == 0) {
        code = GetGrassGrowthStage(record) + 13;
    } else {
        code = -1;
    }
    out->kind = 0;
    out->index = code;
}

GrassRecord* FieldMarker::Record() {
    return GetGrassPatchRecord(gSaveGame, index);
}

s32 FieldMarker::Receive(ItemMessage* event) {
    return (this->*grassStates[state].dispatch)(event);
}

#ifdef AWL_HOST
extern "C" s32 HandleGrassPatchInteraction(FieldMarker* self, const FieldEvent* event) {
    switch (event->kind) {
    case 1:
        if (itemTable[event->item].category == 2) {
            self->state = 1;
            return 0;
        }
        break;
    case 21: {
        s32 stage = GetGrassGrowthStage(self->Record());
        if (stage == 0) return 3;
        CopyCurrentGameTime(&self->time);
        self->state = 2;
        self->phase = static_cast<s32>(event->data) / stage + 1;
        return 0;
    }
    case 28:
        return 1;
    }
    return 3;
}
#else
extern "C" s32 HandleGrassPatchInteraction(u8* self, StateEvent* event) {
    switch (event->kind) {
    case 1:
        switch (itemTable[Field<s32>(event, 0xC)].category) {
        case 2:
            Field<s8>(self, 0x70) = 1;
            return 0;
        }
        break;
    case 21: {
        CopyCurrentGameTime(self + 0x74);
        Field<s8>(self, 0x70) = 2;
        void* record = GetGrassPatchRecord(gSaveGame, Field<u16>(self, 0x72));
        Field<s8>(self, 0x71) = Field<s32>(event, 8) / GetGrassGrowthStage(record) + 1;
        return 0;
    }
    case 28:
        return 1;
    }
    return 3;
}
#endif

static inline void ShowEffect(void* record, Vec* position) {
    Vec up = fieldUp;
    s32 kind = GetGrassVariant(record);
    s32 effect = 31;
    if (!kind) {
        effect = 30;
    }
    CreateWorldEffect(gEffectManager, effect, position, &unitZ, &up, 0, 0.0f);
}

#ifdef AWL_HOST
extern "C" s32 FinishGrassCutting(FieldMarker* self, const FieldEvent* event) {
    if (event->kind != 28) return 3;
    GrassRecord* record = self->Record();
    ShowEffect(record, &self->position);
    SetGrassGrowthStage(record, 0);
    LimitedValue<s16>& supply = gSaveGame->field27E40;
    supply.Set(supply.value + lbl_80346F48);
    self->state = 0;
    return 1;
}
#else
extern "C" s32 FinishGrassCutting(u8* self, StateEvent* event) {
    switch (event->kind) {
    case 28: {
        void* record = GetGrassPatchRecord(gSaveGame, Field<u16>(self, 0x72));
        Vec* position = reinterpret_cast<Vec*>(self + 0x4C);
        ShowEffect(record, position);
        SetGrassGrowthStage(record, 0);
        s32 delta = lbl_80346F48;
        s16& current = Field<s16>(gSaveGame, 0x27E40);
        if (delta < 0) {
            s32 minimum = Field<s16>(gSaveGame, 0x27E44);
            if (minimum - delta <= current) {
                current += delta;
            } else {
                current = minimum;
            }
        } else {
            s32 value = current;
            s32 maximum = Field<s16>(gSaveGame, 0x27E42);
            if (delta <= maximum - value) {
                current = value + delta;
            } else {
                current = maximum;
            }
        }
        Field<u8>(self, 0x70) = 0;
        return 1;
    }
    }
    return 3;
}
#endif

FieldManager::FieldManager() : Singleton<FieldManager, &gFieldManager>(this), patches(0) {
    RegisterScheduledTask(gTasks, this, 0x7002);
    for (int i = 0; i < 4; ++i) {
        objects[i] = 0;
    }
    resource = 0;
    palette = 0;
    ClearBatches();
}

inline TaskLinks::~TaskLinks() {}

FieldManager::~FieldManager() {
    Unload();
}

#ifdef AWL_HOST
extern "C" void AwlCreateFieldManager(const char* source, int line) {
    new (source, line) FieldManager;
}
#endif

void FieldManager::Load() {
#ifdef AWL_HOST
    GrassFiles* files = &grassFiles;
#else
    GrassResources* files = &lbl_802B2AA8;
#endif
    ItemGroups* groups = gItemGroups;
    patches = new (files->source, 337) FieldMarker[572];
    FieldMarker* patch = patches;
    for (u32 i = 0; i < 572; ++i, ++patch) {
        patch->index = i;
        patch->id = 632 + i;
        patch->type = 4;
        patch->group = 0;
        RegisterPositionedActor(groups, patch);
        Vec position = {0.0f, 0.0f, 0.0f};
        position.x = 0.5f + (181 + i / 22);
        position.y = 13.0f;
        position.z = 0.5f + (128 + i % 22);
        f64 height = position.y;
        SetActorLocation(&static_cast<ItemGroup59&>(*patch), 2, &position);
        Bounds bounds(position.x - 0.5f, static_cast<f32>(height), position.z - 0.5f,
                      0.5f + position.x, 1.0f + static_cast<f32>(height), 0.5f + position.z);
        InitVisibilityObject(&patch->effect, &bounds);
    }
#ifdef AWL_HOST
    if (gSaveGame->facility0) {
#else
    if (Field<u8>(gSaveGame, 0x299A4)) {
#endif
        SetClearing();
    }
    LoadGpl(&resource, files->model);
    LoadTexturePalette(&palette, files->palette);
    LoadModels();
}

FieldMarker::~FieldMarker() {}

void FieldManager::Unload() {
    for (u32 i = 0; i < 4; ++i) {
        if (objects[i]) {
            ReleaseDisplayObject(&objects[i]);
            objects[i] = 0;
        }
    }
    if (resource) {
        CloseGpl(&resource);
        resource = 0;
    }
    if (palette) {
        CloseTexturePalette(&palette);
        palette = 0;
    }
    if (patches) {
        delete[] patches;
        patches = 0;
    }
}

void FieldManager::SetClearing() {
    if (patches) {
        FieldMarker* end = patches + 572;
        for (FieldMarker* patch = patches; patch < end; ++patch) {
            Vec position = patch->position;
            if (192 <= position.x && position.x <= 196 && 133 <= position.z && position.z <= 137) {
                patch->state = 3;
            }
        }
    }
}

s32 FieldManager::BeginUpdate(u32 events) {
    if (patches) {
        if (events & 0x10) {
            GameTime* clock = gClock;
            (this->*seasonHandlers[clock->Season()])(clock->Day());
        }
        FieldMarker* end = patches + 572;
        for (FieldMarker* patch = patches; patch < end; ++patch) {
            (patch->*grassStates[patch->state].update)(events);
        }
    }
    return 0;
}

s32 FieldManager::EndUpdate(u32) {
    if (patches) {
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return 0;
}

s32 FieldManager::LateUpdate(u32) {
    if (patches) {
        ClearBatches();
#ifdef AWL_HOST
        s32 mode = gSceneController->currentMode;
#else
        s32 mode = Field<s32>(gSceneController, 0x68);
#endif
        if (mode != 1 && mode != 2) {
            return 0;
        }
        Bounds area(181, 13, 128, 207, 14, 150);
        if (!AreBoundsVisible(gOcclusionManager, &area)) {
            return 0;
        }
        s32 texture;
        u16 index;
        void* record;
        FieldMarker* end = patches + 572;
        GrassList visible;
        ClearGrassDrawList(&visible);
        for (FieldMarker* patch = patches; patch < end; ++patch) {
            if (patch->state != 3) {
                record = GetGrassPatchRecord(gSaveGame, patch->index);
                GetGrassGrowthStage(record);
                if (IsVisibilityObjectVisible(&patch->effect)) {
                    index = patch->index;
                    texture = GetGrassVariant(record);
                    AppendGrassDraw(&visible, GrassDraw(GetGrassGrowthStage(record), texture, index));
                }
            }
        }
        u16* indices = this->indices;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 2; ++j) {
                u32 count = 0;
                for (u32 k = 0; k < visible.count; ++k) {
                    GrassDraw& entry = visible.entries[k];
                    GrassDraw draw = entry;
                    if (draw.index != 572 && draw.growth == i && draw.texture == j) {
                        indices[count++] = draw.index;
                    }
                }
                if (count) {
                    GrassBatch& batch = batches[i][j];
                    batch.count = count;
                    batch.indices = indices;
                    indices += count;
                }
            }
        }
        gTasks->DrawQueue::Register(this, 0x3001);
    }
    return 0;
}

s32 FieldManager::Draw(u32) {
    if (patches) {
        Wind::Manager* manager = Wind::Manager::Instance();
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 2; ++j) {
                GrassBatch& batch = batches[i][j];
                u32 count = batch.Count();
                if (count) {
                    GplInstance* object = objects[i];
                    object->SetTexture(0, palette->Entry(j + i * 2));
                    BeginInstances(object);
                    for (u32 k = 0; k < count; ++k) {
                        Vec& pos = patches[batch.indices[k]].position;
                        Mtx matrix;
                        PSMTXTrans(matrix, pos.x, pos.y, pos.z);
                        ApplyGrassWindTransform(manager, matrix, matrix);
                        DrawInstance(matrix);
                    }
                    EndInstances();
                }
            }
        }
        ClearBatches();
    }
    return 0;
}

extern "C" void UpdateWinterGrassVariants(FieldManager*, u32 day) {
    if (day >= 7) {
        GrassSave* save = GrassSaveManager::Instance();
        u32 offset = (day - 7) * 143;
        for (u32 i = 0; i < 572; ++i) {
            u32 distance = i - offset;
            u32 remaining = distance > 0 ? distance : 0;
            if (100 - remaining * 100 / 572 >= NextRandom() % 100) {
                SetGrassVariant(GetGrassPatchRecord(save, i), 0);
            }
        }
    }
}

u8 FieldManager::FindPatch(Vec* result, const Vec* point, s32 minimum) {
    Vec* position;
    f32 distance = 0.0f;
    u8 found = 0;
    FieldMarker* end = patches + 572;
    for (FieldMarker* patch = patches; patch < end; ++patch) {
        if (GetGrassGrowthStage(GetGrassPatchRecord(gSaveGame, patch->index)) >= minimum) {
            position = &patch->position;
            f32 squared = PSVECSquareDistance(position, point);
            if (!found || (found && distance >= squared)) {
                result->x = position->x;
                result->y = position->y;
                result->z = position->z;
                found = 1;
                distance = squared;
            }
        }
    }
    return found;
}

void FieldManager::ClearBatches() {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 2; ++j) {
            batches[i][j].count = 0;
            batches[i][j].indices = 0;
        }
    }
}

GrassBatch::GrassBatch() : count(0), indices(0) {}

GrassDraw::GrassDraw() : growth(0), texture(0), index(572) {}

#ifndef AWL_HOST
inline CropActor::~CropActor() {}
#endif
