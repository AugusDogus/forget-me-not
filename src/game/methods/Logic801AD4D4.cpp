#include "dolphin/types.h"
#include "dolphin/gx.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/RuntimeTexture.h"
#include "game/TevSetup.h"
#include "game/Texture.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "sdk/water.h"
#else
struct RenderBase {
    virtual ~RenderBase();
    virtual void Begin();
    virtual void End();
    virtual void Setup() = 0;
    virtual void Reset() = 0;

    bool enabled;
};

struct RenderObject : RenderBase {
    RenderObject();
    virtual ~RenderObject();
    virtual void Setup();
    virtual void Reset();

    u8 data[0xD8];
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
};

RenderObject::RenderObject() {
    enabled = false;
    red = green = blue = alpha = 255;
}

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
    s32 field04;
    GXTexObj texture;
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

    struct Wave {
        Vec offset;
        Vec velocity;
        f32 scale;
        Mtx matrix;
    };

    Wave waves[2];
    s32 mode;
    Mtx projection;
};
#endif

extern "C" {
TexturePalette* lbl_803495A4;
RuntimeTexture* waterNormalMapTexture;
extern GXTexObj* materialTextureSlots[8];
extern GXColor materialTevColors[8];

void GenerateWaterNormalMap(RuntimeTexture*, TextureEntry*, f32);
void GXInitTexObjFilter(GXTexObj*, GXTexFilter, GXTexFilter);
void* GXGetTexObjUserData(const GXTexObj*);
void GXLoadTexObjPreLoaded(GXTexObj*, GXTexRegion*, GXTexMapID);
void GXSetTexCoordCylWrap(GXTexCoordID, GXBool, GXBool);
void GXSetTexCoordBias(GXTexCoordID, GXBool, GXBool);

GXTexObj* LoadWaterNormalMap() {
    LoadTexturePalette(&lbl_803495A4, "mapwater-bump.tpl");
    TextureEntry* entry = lbl_803495A4->Entry(0);
    u32 width = entry->image->width;
    u32 height = entry->image->height;
    waterNormalMapTexture =
        new ("ShaderWater.cpp", 689) RuntimeTexture(width, height, GX_TF_IA8, GX_REPEAT, GX_LINEAR);
    GenerateWaterNormalMap(waterNormalMapTexture, entry, height);
    return &waterNormalMapTexture->texture;
}

void ReleaseWaterNormalMap() {
    delete waterNormalMapTexture;
    waterNormalMapTexture = NULL;
    CloseTexturePalette(&lbl_803495A4);
}
}

void FoamSurface::SetTexture(GXTexObj* source) {
    texture = *source;
    GXInitTexObjWrapMode(&texture, GX_CLAMP, GX_CLAMP);
    GXInitTexObjFilter(&texture, GX_LINEAR, GX_LINEAR);
}

static inline void LoadWaterTexture(GXTexObj* texture, GXTexMapID map) {
    GXTexRegion* region = static_cast<GXTexRegion*>(GXGetTexObjUserData(texture));
    if (region) {
        GXLoadTexObjPreLoaded(texture, region, map);
    } else {
        GXLoadTexObj(texture, map);
    }
}

extern "C" void ConfigureFoamSurfaceMaterial(MaterialState*) {
    TevSetup setup(false);
    GXTexMapID map = setup.Texture();
    GXChannelID channel = setup.Color();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    LoadWaterTexture(materialTextureSlots[0], map);
    GXTexCoordID coord = setup.Coord();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    SetTexCoordScale(coord, 128, 128);
    GXSetTexCoordCylWrap(coord, GX_FALSE, GX_FALSE);
    GXSetTexCoordBias(coord, GX_FALSE, GX_FALSE);
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
    GXSetTevColor(GX_TEVREG0, materialTevColors[0]);

    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, swap, swap);
    setup.Append(coord, map, channel);

    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    setup.Apply();
}

static const Vec waveEye = {0.0f, 0.0f, 0.0f};
static const Vec waveUp = {1.0f, 0.0f, 0.0f};
static const Vec waveTarget = {0.0f, -1.0f, 0.0f};

extern "C" {
void* __memcpy(void*, const void*, u32);
void C_MTXLightOrtho(Mtx, f32, f32, f32, f32, f32, f32, f32, f32);
void PSMTXTrans(Mtx, f32, f32, f32);
}

WaveLayer::WaveLayer(WaterSurface* surface) {
    shader = surface;
    for (u32 i = 0; i < 2; ++i) {
        waves[i].offset.x = 0.0f;
        waves[i].offset.y = 0.0f;
        waves[i].offset.z = 0.0f;
        waves[i].velocity.x = 0.0f;
        waves[i].velocity.y = 0.0f;
        waves[i].velocity.z = 0.0f;
        waves[i].scale = 1.0f;
        mode = 0;
    }
    Mtx view, ortho;
    Vec eye, up, target;
    __memcpy(&target, &waveTarget, sizeof(Vec));
    __memcpy(&up, &waveUp, sizeof(Vec));
    __memcpy(&eye, &waveEye, sizeof(Vec));
    C_MTXLookAt(view, &eye, &up, &target);
    C_MTXLightOrtho(ortho, 1.0f, 0.0f, 0.0f, 1.0f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(ortho, view, projection);
}

void WaveLayer::Update() {
    for (u32 i = 0; i < 2; ++i) {
        Wave& wave = waves[i];
        wave.offset.x += wave.velocity.x;
        wave.offset.y += wave.velocity.y;
        wave.offset.z += wave.velocity.z;
        f32 scale = 1.0f / wave.scale;
        PSMTXTrans(wave.matrix, -wave.offset.x, -wave.offset.y, -wave.offset.z);
        PSMTXScaleApply(wave.matrix, wave.matrix, scale, scale, scale);
        switch (mode) {
        default:
        case 0:
            PSMTXConcat(projection, wave.matrix, wave.matrix);
            break;
        case 12:
            break;
        }
    }
}
