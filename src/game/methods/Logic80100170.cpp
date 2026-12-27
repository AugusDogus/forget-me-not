#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Geometry.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/Task.h"
#include "dolphin/gx/GXPixel.h"

struct WaterWave {
    f32 angle, speed, scale;
};

struct WaterPreset {
    WaterWave waves[2];
    s32 mode;
};

WaterPreset waterPresets[8] = {
    {{{2.9f, 0.08f, 10.0f}, {3.3f, 0.05f, 7.0f}}, 0},
    {{{6.2f, 0.09f, 49.8f}, {3.1f, 0.05f, 15.8f}}, 0},
    {{{5.4f, 0.02f, 10.0f}, {2.0f, 0.01f, 8.9f}}, 0},
    {{{4.71f, 0.05f, 3.0f}, {4.63f, 0.02f, 1.5f}}, 12},
    {{{4.74f, 0.04f, 0.51f}, {4.65f, 0.67f, 1.27f}}, 12},
};

struct WaterShader {
    virtual ~WaterShader() {}

    virtual void Begin() {
        Apply();
    }

    virtual void End() {
        Reset();
    }

    virtual void Apply() = 0;
    virtual void Reset() = 0;
};

struct WaterSurface : WaterShader {
    WaterSurface();
    virtual ~WaterSurface();
    void Apply();
    void Reset();
    void SetTextures(GXTexObj*, GXTexObj*, GXTexObj*);
    void Update(Vec* position);
    void SetColor(GXColor color);
    u8 data[0xE4 - sizeof(WaterShader)];
};

struct FoamSurface : WaterShader {
    virtual ~FoamSurface() {}

    void Apply();
    void Reset();
    void SetTexture(GXTexObj*);
    void Update();
    u8 data[0x28 - sizeof(WaterShader)];
};

struct WaterLayer {
    virtual ~WaterLayer();
    virtual void Update();
    virtual void Begin();
    virtual void End();
    virtual void Apply();
    virtual void Reset();
    WaterShader* shader;
};

struct WaveLayer : WaterLayer {
    WaveLayer(WaterSurface*);
    virtual ~WaveLayer();
    void Update();
    void Apply();
    void SetVelocity(s32 index, const Vec* velocity);
    void SetScale(s32 index, f32 scale);
    void SetMode(s32 mode);
    u8 data[0xD4 - sizeof(WaterLayer)];
};

struct FoamLayer : WaterLayer {
    FoamLayer(FoamSurface*);
    virtual ~FoamLayer();
    void Update();
    void Apply();
    void SetPhase(s32 phase);
    s32 phase;
    f32 offset;
    f32 speed;
};

struct MapWater : Task {
    MapWater();
    virtual ~MapWater();
    s32 BeginUpdate(u32);
    s32 LateUpdate(u32);
    s32 Draw(u32);

    void Load(ObjectTreeData* data, GplResource* resource);
    void DrawTree(ObjectTreeData* data, bool foam);
    void Unload();
    void CreateEffects();
    void ReleaseEffects();

    ObjectTreeData* tree;
};

extern "C" {
WaterPreset lbl_802F39F0;

GplInstance** mapWaterObjects;
s32 mapWaterObjectCount;
WaterSurface* mapWaterSurface;
WaveLayer* mapWaterKind1Waves;
WaveLayer* mapWaterKind2Waves;
WaveLayer* mapWaterDefaultWaves;
WaveLayer* mapWaterVerticalWaves;
FoamSurface* mapFoamSurface;
FoamLayer* mapFoamLayers[2];
GXColor mapWaterColor;
bool lbl_8034931C;
s32 lbl_80349320;
s32 lbl_80349324;
s32 lbl_80349328;

Vec* GetCameraPosition(Camera*);
}

MapWater::MapWater() : tree(NULL) {
    lbl_80349320 = 0;
    lbl_802F39F0 = waterPresets[0];
    lbl_80349324 = -1;
    lbl_80349328 = 0;
    for (u32 i = 5; i < 8; ++i) {
        waterPresets[i] = waterPresets[0];
    }
    mapWaterColor.r = mapWaterColor.g = mapWaterColor.b = mapWaterColor.a = 255;
}

MapWater::~MapWater() {
    Unload();
}

static inline void ReleaseModels() {
    s32 i;
    if (mapWaterObjectCount != 0) {
        for (i = 0; i < mapWaterObjectCount; ++i) {
            ReleaseDisplayObject(&mapWaterObjects[i]);
        }
        delete[] mapWaterObjects;
        mapWaterObjects = NULL;
    }
}

void MapWater::Unload() {
    ReleaseModels();
    ReleaseEffects();
}

void MapWater::ReleaseEffects() {
    delete mapWaterSurface;
    mapWaterSurface = NULL;
    delete mapFoamSurface;
    mapFoamSurface = NULL;
    delete mapWaterKind1Waves;
    mapWaterKind1Waves = NULL;
    delete mapWaterKind2Waves;
    mapWaterKind2Waves = NULL;
    delete mapWaterDefaultWaves;
    mapWaterDefaultWaves = NULL;
    delete mapWaterVerticalWaves;
    mapWaterVerticalWaves = NULL;
    for (s32 i = 0; i < 2; ++i) {
        delete mapFoamLayers[i];
        mapFoamLayers[i] = NULL;
    }
}

s32 MapWater::LateUpdate(u32) {
    if (lbl_8034931C) {
        lbl_8034931C = false;
        SetDisplayCacheMode(2);
        ReleaseEffects();
        CreateEffects();
        SetDisplayCacheMode(0);
    }
    mapWaterSurface->Update(GetCameraPosition(gCamera));
    mapFoamSurface->Update();
    mapWaterKind1Waves->Update();
    mapWaterKind2Waves->Update();
    mapWaterDefaultWaves->Update();
    mapWaterVerticalWaves->Update();
    for (s32 i = 0; i < 2; ++i) {
        mapFoamLayers[i]->Update();
    }
    mapWaterSurface->SetColor(mapWaterColor);
    gTasks->DrawQueue::Register(this, 0x8001);
    return 0;
}

struct WaterCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    WaterCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        depth = 0;
        stack[0].node = root;
        stack[0].branch = 0;
        offset = 0;
    }

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return 0;
        }
        return stack[depth].node;
    }

    void Pop() {
        ObjectNode* node = stack[depth].node;
        if (node->Leaf()) {
            offset += node->count;
        }
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
    }

    void Skip() {
        if (depth < 0) {
            return;
        }
        offset += stack[depth].node->count;
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
        Next();
    }

    void Next() {
        while (depth >= 0) {
            Frame& frame = stack[depth];
            while (frame.branch < 4) {
                ObjectNode* child = frame.node->Child(frame.branch);
                if (child) {
                    Push(child);
                    return;
                }
                ++frame.branch;
            }
            Pop();
        }
    }
};

static inline void CreateModels(ObjectTreeData* tree, GplResource* resource) {
    mapWaterObjectCount = tree->root.count;
    if (mapWaterObjectCount == 0) {
        mapWaterObjects = NULL;
        return;
    }

    mapWaterObjects = new ("MapWater.cpp", 492) GplInstance*[mapWaterObjectCount];
    WaterCursor cursor;
    for (cursor.Begin(&tree->root); cursor.depth >= 0; cursor.Next()) {
        ObjectNode* node = cursor.Current();
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 i;
            u32 offset = cursor.offset;
            for (i = 0; i < node->count; ++i) {
                CreateDisplayObject(&mapWaterObjects[i + offset], resource, node->Point(i)->id % 10000,
                                    NULL);
            }
        }
    }
}

void MapWater::Load(ObjectTreeData* data, GplResource* resource) {
    tree = data;
    tree->Relocate();
    CreateModels(tree, resource);
    CreateEffects();
}

inline Bounds::Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Set(x1, y1, z1, x2, y2, z2);
}

struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
void DrawMapWaterObject(const ObjectPoint*, GplInstance*, bool);
}

void MapWater::DrawTree(ObjectTreeData* data, bool foam) {
    WaterCursor cursor;
    cursor.Begin(&data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                      node->bounds[1].y, node->bounds[1].z);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 offset = cursor.offset;
            for (u32 i = 0; i < node->count; ++i) {
                DrawMapWaterObject(node->Point(i), mapWaterObjects[i + offset], foam);
            }
        }
        cursor.Next();
    }
}

struct WaterTint : WaterShader {
    virtual ~WaterTint() {}

    void Apply();
    void Reset();
    void SetColor(GXColor value);
    GXColor color;
};

extern "C" {
extern void* gSaveGame;
MtxPtr GetCameraView(Camera*);
u32 GetEnvironmentShadeColor(DayTimer*);

void DrawMapWaterObject(const ObjectPoint* point, GplInstance* object, bool foam) {
    u16 kind = point->id / 10000;
    object->SetMatrix(point->transform);
    if ((kind == 3) ^ foam) {
        return;
    }
    switch (kind) {
    default:
    case 0:
        mapWaterDefaultWaves->Begin();
        object->Draw(GetCameraView(gCamera), 0);
        mapWaterDefaultWaves->End();
        break;
    case 1:
        mapWaterKind1Waves->Begin();
        object->Draw(GetCameraView(gCamera), 0);
        mapWaterKind1Waves->End();
        break;
    case 2:
        mapWaterKind2Waves->Begin();
        object->Draw(GetCameraView(gCamera), 0);
        mapWaterKind2Waves->End();
        break;
    case 3: {
        MtxPtr matrix;
        for (s32 i = 0; i < 2; ++i) {
            matrix = object->Matrix();
            PSMTXCopy(point->transform, matrix);
            PSMTXTransApply(matrix, matrix, 16.0f * -mapFoamLayers[i]->offset, 0.0f, 0.0f);
            mapFoamLayers[i]->Begin();
            object->Draw(GetCameraView(gCamera), 0);
            mapFoamLayers[i]->End();
        }
        break;
    }
    case 4:
        if (Field<bool>(gSaveGame, 0x299A4)) {
            mapWaterDefaultWaves->Begin();
            object->Draw(GetCameraView(gCamera), 0);
            mapWaterDefaultWaves->End();
        }
        break;
    case 5:
        mapWaterVerticalWaves->Begin();
        object->Draw(GetCameraView(gCamera), 0);
        mapWaterVerticalWaves->End();
        break;
    case 6:
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        {
            WaterTint tint;
            GXColor color = {155, 197, 68, 96};

            union {
                u32 packed;
                GXColor color;
            } light;

            light.packed = GetEnvironmentShadeColor(gDayTimer);
            color.r = color.r * light.color.r / 255;
            color.g = color.g * light.color.g / 255;
            color.b = color.b * light.color.b / 255;
            tint.SetColor(color);
            tint.Begin();
            object->Draw(GetCameraView(gCamera), 0);
            tint.End();
        }
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
        mapWaterDefaultWaves->Begin();
        object->Draw(GetCameraView(gCamera), 0);
        mapWaterDefaultWaves->End();
        break;
    }
}
}

struct PreloadGroups;

struct WaterTexture {
    u8 data[0x14];
    GXTexObj object;
};

extern "C" {
extern PreloadGroups* gPreloadManager;
WaterTexture* GetPreloadedTexture(PreloadGroups*, s32 group, s32 index);
WaterTexture* GetPreloadedWaterBumpTexture(PreloadGroups*);
f64 cos(f64);
f64 sin(f64);
}

static inline void HorizontalVelocity(Vec& velocity, f32 angle, f32 speed) {
    velocity.x = speed * f32(cos(angle));
    velocity.y = 0.0f;
    velocity.z = speed * -f32(sin(angle));
}

static inline void VerticalVelocity(Vec& velocity, f32 angle, f32 speed) {
    velocity.x = speed * f32(cos(angle));
    velocity.y = speed * -f32(sin(angle));
    velocity.z = 0.0f;
}

static inline void SetupWaves(WaveLayer* layer, const WaterPreset& preset) {
    for (s32 i = 0; i < 2; ++i) {
        const WaterWave& wave = preset.waves[i];
        Vec velocity;
        switch (preset.mode) {
        default:
        case 0:
            HorizontalVelocity(velocity, wave.angle, wave.speed);
            break;
        case 12:
            VerticalVelocity(velocity, wave.angle, wave.speed);
            break;
        }
        layer->SetVelocity(i, &velocity);
        layer->SetScale(i, wave.scale);
    }
    layer->SetMode(preset.mode);
}

static inline PreloadGroups* Textures() {
    return gPreloadManager;
}

void MapWater::CreateEffects() {
    PreloadGroups* textures = Textures();
    mapWaterSurface = new ("MapWater.cpp", 569) WaterSurface;
    mapWaterSurface->SetTextures(&GetPreloadedWaterBumpTexture(textures)->object, &GetPreloadedTexture(textures, 6, 1)->object,
                              &GetPreloadedTexture(textures, 6, 2)->object);
    mapFoamSurface = new ("MapWater.cpp", 574) FoamSurface;
    mapFoamSurface->SetTexture(&GetPreloadedTexture(textures, 6, 0)->object);

    mapWaterKind1Waves = new ("MapWater.cpp", 579) WaveLayer(mapWaterSurface);
    mapWaterKind2Waves = new ("MapWater.cpp", 581) WaveLayer(mapWaterSurface);
    mapWaterDefaultWaves = new ("MapWater.cpp", 583) WaveLayer(mapWaterSurface);
    mapWaterVerticalWaves = new ("MapWater.cpp", 585) WaveLayer(mapWaterSurface);
    SetupWaves(mapWaterKind1Waves, waterPresets[0]);
    SetupWaves(mapWaterKind2Waves, waterPresets[1]);
    SetupWaves(mapWaterDefaultWaves, waterPresets[2]);
    SetupWaves(mapWaterVerticalWaves, waterPresets[3]);
    for (s32 i = 0; i < 2; ++i) {
        mapFoamLayers[i] = new ("MapWater.cpp", 596) FoamLayer(mapFoamSurface);
        mapFoamLayers[i]->SetPhase(i * 240 / 2);
    }
}
