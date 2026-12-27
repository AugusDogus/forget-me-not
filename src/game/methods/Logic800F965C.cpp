#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/GplModifier.h"
#include "game/MapObject.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/Preload.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/MapObject.inl"
#endif

inline ObjectTree::~ObjectTree() {}

struct MapTree : ObjectTree {
    MapTree(void* data);
    virtual ~MapTree();
    MapObject* objects;

    MapObject* At(u32 index) {
        return objects + index;
    }
};

struct LampCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    LampCursor() : depth(-1) {}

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

    u32 Offset() const {
        return offset;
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

struct LampShader : MaterialHook {
    virtual ~LampShader();
    virtual void Begin();
    virtual void End();
    virtual void Apply();
    virtual void Reset();
    GXTexObj texture;
};

struct LampPass : DrawTask {
    MapTree* tree;
};

struct MapLamp : Task {
    MapLamp();
    virtual ~MapLamp();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    MapTree* tree;
    GplResource* resource;
    TexturePalette* palette;
    u8 lit;
};

extern "C" {
LampShader* mapLampShader;
LampShader* mapWindowShaderSlot1;
LampShader* mapWindowShaderSlot2;

extern void* gShadowManager;
extern LampPass lbl_802F3934;
extern LampPass lbl_802F395C;
void ReleaseMapLamps(MapLamp*);
u8 ShouldLightMapLamps(DayTimer*);
bool IsShadowManagerInitialized(void*);
}

static inline PreloadManager* Textures() {
    return gPreloadManager;
}

MapLamp::MapLamp() : tree(NULL), resource(NULL), palette(NULL), lit(0) {}

MapLamp::~MapLamp() {
    ReleaseMapLamps(this);
}

#ifdef AWL_HOST
extern "C" void ApplyMapLampMaterials(MapLamp* self) {
    if (self->lit) {
        const s32 groups[] = {2, 1, 1};
        const s32 indices[] = {0, 0, 2};
        for (s32 i = 0; i < 3; ++i) {
            PreloadTexture* entry = GetPreloadedTexture(gPreloadManager, groups[i], indices[i]);
            self->resource->BindPreloaded(i, &entry->texture, entry->even, entry->odd);
        }
        self->resource->SetHook(0, mapLampShader);
        self->resource->SetHook(1, mapWindowShaderSlot1);
        self->resource->SetHook(2, mapWindowShaderSlot2);
    } else if (self->palette) {
        for (s32 i = 0; i < 3; ++i) self->resource->Bind(i, self->palette);
        for (s32 i = 0; i < 3; ++i) self->resource->SetHook(i, NULL);
    }
}

extern "C" void SetMapLampPalette(MapLamp* self, TexturePalette* palette) {
    self->palette = palette;
}
#endif

s32 MapLamp::BeginUpdate(u32) {
    u8 on = ShouldLightMapLamps(gDayTimer);
    if (on != lit) {
        lit = on;
#ifdef AWL_HOST
        ApplyMapLampMaterials(this);
#else
        if (lit) {
            PreloadManager* textures = Textures();
            PreloadTexture* texture = GetPreloadedTexture(textures, 2, 0);
            resource->BindPreloaded(0, &texture->texture, texture->even, texture->odd);
            texture = GetPreloadedTexture(textures, 1, 0);
            resource->BindPreloaded(1, &texture->texture, texture->even, texture->odd);
            texture = GetPreloadedTexture(textures, 1, 2);
            resource->BindPreloaded(2, &texture->texture, texture->even, texture->odd);
            resource->SetHook(0, mapLampShader);
            resource->SetHook(1, mapWindowShaderSlot1);
            resource->SetHook(2, mapWindowShaderSlot2);
        } else if (palette) {
            resource->Bind(0, palette);
            resource->Bind(1, palette);
            resource->Bind(2, palette);
            resource->SetHook(0, NULL);
            resource->SetHook(1, NULL);
            resource->SetHook(2, NULL);
        }
#endif
    }
    if (!lit) {
        return 0;
    }
    gTasks->DrawQueue::Register(&lbl_802F3934, 0x8002);
    if (IsShadowManagerInitialized(gShadowManager)) {
        gTasks->DrawQueue::Register(&lbl_802F395C, 0x61);
    }
    return 0;
}

extern "C" void ReleaseMapLamps(MapLamp* self) {
    delete self->tree;
    self->tree = NULL;
    delete mapLampShader;
    delete mapWindowShaderSlot1;
    delete mapWindowShaderSlot2;
}

inline Bounds::Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Set(x1, y1, z1, x2, y2, z2);
}

struct OcclusionManager;

extern "C" {
extern OcclusionManager* gOcclusionManager;
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Bounds*, f32);
void DrawLampGlowNode(LampPass*, ObjectNode*);
void DrawLampReflectionNode(LampPass*, ObjectNode*);
void ConfigureLampTextureStage();
}

extern "C" s32 DrawMapLampGlows(LampPass* self) {
    LampCursor cursor;
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    cursor.Begin(&self->tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                      node->bounds[1].y, node->bounds[1].z);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            DrawLampGlowNode(self, node);
        }
        cursor.Next();
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    return 0;
}

extern "C" s32 DrawMapLampReflections(LampPass* self) {
    LampCursor cursor;
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    BindPreloadedTexture(GetPreloadedTexture(gPreloadManager, 2, 2), GX_TEXMAP0);
    ConfigureLampTextureStage();
    cursor.Begin(&self->tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x - 8.0f, node->bounds[0].y, node->bounds[0].z - 8.0f,
                      8.0f + node->bounds[1].x, node->bounds[1].y, 8.0f + node->bounds[1].z);
        if (!IsSphereInShadowView(gOcclusionManager, &bounds, bounds.radius)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            DrawLampReflectionNode(self, node);
        }
        cursor.Next();
    }
    return 0;
}

extern "C" void InitializeMapLamps(MapLamp* self, void* data, GplResource* resource) {
    u32 offset;
    MapObject* object;
    u32 i;
    PreloadManager* textures;
    self->resource = resource;
    gClock->Chapter();
    self->tree = new ("MapLamp.cpp", 133) MapTree(data);
    lbl_802F3934.tree = self->tree;
    lbl_802F395C.tree = self->tree;

    LampCursor cursor;
    for (cursor.Begin(&self->tree->data->root); cursor.depth >= 0; cursor.Next()) {
        ObjectNode* node = cursor.Current();
        if (cursor.stack[cursor.depth].node->Leaf()) {
            offset = cursor.Offset();
            for (i = 0; i < node->count; ++i) {
                object = self->tree->At(i + offset);
                object->enabled = 1;
                object->SetRadius(0.3f);
                object->kind = 1;
                Vec position;
                PSMTXMultVec(node->Point(i)->transform, &origin, &position);
                object->transformed = false;
                object->position.x = position.x;
                object->position.y = position.y;
                object->position.z = position.z;
                object->Attach();
            }
        }
    }

    mapLampShader = new ("MapLamp.cpp", 181) LampShader;
    mapWindowShaderSlot1 = new ("MapLamp.cpp", 182) LampShader;
    mapWindowShaderSlot2 = new ("MapLamp.cpp", 183) LampShader;
    textures = Textures();
    mapLampShader->texture = GetPreloadedTexture(textures, 2, 1)->texture;
    mapWindowShaderSlot1->texture = GetPreloadedTexture(textures, 1, 1)->texture;
    mapWindowShaderSlot2->texture = GetPreloadedTexture(textures, 1, 3)->texture;
    self->lit = ShouldLightMapLamps(gDayTimer);
}

struct Billboard {
    Billboard();
    ~Billboard();
    u32 field00;
    Vec position;
    u8 data[0x28];
    GXColor color;
    u8 tail[0x30];
};

struct LampBillboard : Billboard {
    ~LampBillboard();
};

extern "C" {
MtxPtr GetShadowLightViewMatrix();
MtxPtr GetCameraView(Camera*);
void SetBillboardBounds(LampBillboard*, f32, f32, f32, f32);
void DrawPreloadedBillboard(LampBillboard*, MtxPtr, PreloadTexture*);
extern LampBillboard lampBillboard;
}

extern "C" void DrawLampGlowBillboard(void*, const ObjectPoint* point, const Vec* offset, s32 index) {
    Vec position = {0.0f, 0.0f, 0.0f};
    PSMTXMultVec(point->transform, offset, &position);
    lampBillboard.position.x = position.x;
    lampBillboard.position.y = position.y;
    lampBillboard.position.z = position.z;
    f32 radius = 2.5f;
    SetBillboardBounds(&lampBillboard, -radius, radius, radius, -radius);
    f32 brightness = 255.0f;
    lampBillboard.color.r = brightness;
    lampBillboard.color.g = brightness;
    lampBillboard.color.b = brightness;
    lampBillboard.color.a = 255;
    PreloadTexture* texture = GetPreloadedTexture(gPreloadManager, 2, index);
    DrawPreloadedBillboard(&lampBillboard, GetCameraView(gCamera), texture);
}

extern "C" void DrawLampReflectionQuad(void*, const ObjectPoint* point) {
    GXLoadPosMtxImm(GetShadowLightViewMatrix(), GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    f32 x = point->transform[0][3];
    f32 y = point->transform[1][3];
    f32 z = point->transform[2][3];
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x - 8.0f, y, z - 8.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(8.0f + x, y, z - 8.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(8.0f + x, y, 8.0f + z);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(x - 8.0f, y, 8.0f + z);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
}

MapTree::MapTree(void* source) : ObjectTree(source) {
    objects = new ("QuadTree.h", 333) MapObject[data->root.count];
}

MapTree::~MapTree() {
    delete[] objects;
}
