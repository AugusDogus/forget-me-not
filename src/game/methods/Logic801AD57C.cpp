#include "dolphin/gx.h"
#include "game/DisplayObject.h"
#include "game/TevSetup.h"
#include "game/Texture.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "sdk/gx_between.h"
#include "sdk/water.h"
typedef WaterSurface IndirectMaterial;
#else
struct IndirectMaterial {
    u32 field00;
    bool active;
    GXTexObj textures[3];
    Mtx texMatrix;
    Mtx projection;
    f32 indirect[2][3];
    GXColor tint;
};
#endif

struct ImageSize {
    u32 width, height;
};

extern "C" {
extern GXTexObj* materialTextureSlots[8];
extern MtxPtr materialTextureMatrices[8];
extern GXColor materialTevColors[8];
extern GXTexGenSrc materialShaderOptions[8];

f32 (*lbl_80349578)[3];
ImageSize waterDisplacementTextureSize;
ImageSize waterBaseTextureSize;
ImageSize lbl_80349598;
s32 lbl_803495A0;

void GXInitTexObjFilter(GXTexObj* texture, GXTexFilter minFilter, GXTexFilter magFilter);
void* GXGetTexObjUserData(const GXTexObj* texture);
void GXLoadTexObjPreLoaded(GXTexObj* texture, GXTexRegion* region, GXTexMapID map);
void GXSetIndTexMtx(GXIndTexMtxID id, const f32 matrix[2][3], s8 exponent);
void GXSetNumIndStages(u8 count);
void GXSetTevIndirect(GXTevStageID stage, GXIndTexStageID indirect, GXIndTexFormat format,
                      GXIndTexBiasSel bias, GXIndTexMtxID matrix, GXIndTexWrap wrapS,
                      GXIndTexWrap wrapT, GXBool addPrev, GXBool utcLod, GXIndTexAlphaSel alpha);
void GXSetIndTexOrder(GXIndTexStageID stage, GXTexCoordID coord, GXTexMapID map);
void GXSetIndTexCoordScale(GXIndTexStageID stage, GXIndTexScale scaleS, GXIndTexScale scaleT);

s32 GetTextureWidthExponent(u32 width);
void ConfigureWaterSurfaceMaterial(MaterialState*);

void SetWaterSurfaceTextures(IndirectMaterial* self, const GXTexObj* first, const GXTexObj* second,
                 const GXTexObj* third) {
    if (self->active) {
        return;
    }
    self->active = true;
    self->textures[0] = *first;
    waterDisplacementTextureSize.width = GXGetTexObjWidth(first);
    waterDisplacementTextureSize.height = GXGetTexObjHeight(first);

    self->textures[1] = *second;
    GXInitTexObjWrapMode(&self->textures[1], GX_CLAMP, GX_CLAMP);
    GXInitTexObjFilter(&self->textures[1], GX_LINEAR, GX_LINEAR);
    waterBaseTextureSize.width = GXGetTexObjWidth(&self->textures[1]);
    waterBaseTextureSize.height = GXGetTexObjHeight(&self->textures[1]);
    lbl_803495A0 = GetTextureWidthExponent(waterBaseTextureSize.width) - 8;

    self->textures[2] = *third;
    GXInitTexObjWrapMode(&self->textures[2], GX_CLAMP, GX_CLAMP);
    GXInitTexObjFilter(&self->textures[2], GX_LINEAR, GX_LINEAR);
    lbl_80349598.width = GXGetTexObjWidth(&self->textures[2]);
    lbl_80349598.height = GXGetTexObjHeight(&self->textures[2]);
}

static inline void BindTint(GXColor color) {
    materialTevColors[0].r = color.r;
    materialTevColors[0].g = color.g;
    materialTevColors[0].b = color.b;
    materialTevColors[0].a = color.a;
}

void ApplyWaterSurfaceShader(IndirectMaterial* self) {
    EnableTextures(false);
    SetMaterialCallback(ConfigureWaterSurfaceMaterial);
    materialTextureSlots[0] = &self->textures[0];
    materialTextureSlots[1] = &self->textures[1];
    materialTextureSlots[2] = &self->textures[2];
    materialTextureMatrices[2] = self->texMatrix;
    materialTextureMatrices[3] = self->projection;
    BindTint(self->tint);
}

s32 GetTextureWidthExponent(u32 width) {
    s32 shift = -1;
    while (width) {
        width >>= 1;
        ++shift;
    }
    return shift;
}

static inline void LoadTexture(GXTexObj* texture, GXTexMapID map) {
    GXTexRegion* region = static_cast<GXTexRegion*>(GXGetTexObjUserData(texture));
    if (region) {
        GXLoadTexObjPreLoaded(texture, region, map);
    } else {
        GXLoadTexObj(texture, map);
    }
}

void ConfigureWaterSurfaceMaterial(MaterialState*) {
    TevSetup setup(false);
    GXTexMapID displacement = setup.Texture();
    GXTexMapID base = setup.Texture();
    u32 matrix0 = setup.Matrix();
    u32 matrix1 = setup.Matrix();
    u32 matrix2 = setup.Matrix();
    GXTexCoordID coord0 = setup.Coord();
    GXTexCoordID coord1 = setup.Coord();
    GXTexCoordID coord2 = setup.Coord();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    GXChannelID channel = setup.Color();
    GXTevStageID stage;
    const GXTexGenSrc source = materialShaderOptions[0];

    GXSetTexCoordGen(coord0, GX_TG_MTX2x4, source, matrix0);
    SetTexCoordScale(coord0, waterDisplacementTextureSize.width, waterDisplacementTextureSize.height);
    GXSetTexCoordGen(coord1, GX_TG_MTX2x4, source, matrix1);
    SetTexCoordScale(coord1, waterDisplacementTextureSize.width, waterDisplacementTextureSize.height);
    GXSetTexCoordGen(coord2, GX_TG_MTX2x4, GX_TG_POS, matrix2);
    SetTexCoordScale(coord2, waterBaseTextureSize.width, waterBaseTextureSize.height);
    GXLoadTexMtxImm(materialTextureMatrices[0], matrix0, GX_MTX2x4);
#ifdef AWL_HOST
    awl::gx::between::wave(materialTextureMatrices[0], matrix0);
#endif
    GXLoadTexMtxImm(materialTextureMatrices[1], matrix1, GX_MTX2x4);
#ifdef AWL_HOST
    awl::gx::between::wave(materialTextureMatrices[1], matrix1);
#endif
    GXLoadTexMtxImm(materialTextureMatrices[2], matrix2, GX_MTX2x4);
    LoadTexture(materialTextureSlots[0], displacement);
    LoadTexture(materialTextureSlots[1], base);
    GXSetIndTexMtx(GX_ITM_0, lbl_80349578, lbl_803495A0);

    stage = setup.Stage();
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
    SetStageSwap(stage, swap, swap);
    GXSetTevColor(GX_TEVREG0, materialTevColors[0]);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);

    stage = setup.Stage();
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
    SetStageSwap(stage, swap, swap);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setup.Append(coord2, base, GX_COLOR_NULL);

    GXSetNumIndStages(2);
    GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_ST, GX_ITM_0, GX_ITW_0,
                     GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, coord0, displacement);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_ITF_8, GX_ITB_ST, GX_ITM_0, GX_ITW_OFF,
                     GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, coord1, displacement);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    setup.Apply();
}
}

// The texture block descriptors and view vectors share a read-only data pool.
static const Vec eye = {0.0f, 0.0f, 0.0f};
static const Vec down = {0.0f, -1.0f, 0.0f};
static const Vec forward = {0.0f, 0.0f, -1.0f};

extern "C" void C_MTXLightOrtho(Mtx out, f32 top, f32 bottom, f32 left, f32 right, f32 scaleS,
                                f32 scaleT, f32 transS, f32 transT);

static inline void SetView(Mtx view, const Vec& from, const Vec& up, const Vec& to) {
    C_MTXLookAt(view, &from, &up, &to);
}

extern "C" void UpdateWaterSurfaceProjection(IndirectMaterial* self, const Vec* position) {
    Mtx scale, view, projection;
    PSMTXScale(scale, 0.0f, 0.0f, 0.0f);
    PSMTXTransApply(scale, self->texMatrix, 0.5f, 0.5f, 0.0f);
    PSMTXIdentity(scale);
    self->indirect[0][0] = 0.5f * scale[0][0];
    self->indirect[0][1] = 0.5f * scale[0][1];
    self->indirect[0][2] = 0.5f * scale[0][2];
    self->indirect[1][0] = 0.5f * scale[1][0];
    self->indirect[1][1] = 0.5f * scale[1][1];
    self->indirect[1][2] = 0.5f * scale[1][2];
    lbl_80349578 = self->indirect;

    f32 x = position->x;
    f32 z = position->z;
    SetView(view, (Vec){x, 0.0f, z}, (Vec){1.0f + x, 0.0f, z}, (Vec){x, -1.0f, z});
    C_MTXLightOrtho(projection, 100.0f, -100.0f, -100.0f, 100.0f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(projection, view, self->projection);
}

#ifdef AWL_HOST
#include "game/RuntimeTexture.h"
typedef RuntimeTexture NormalMap;
#else
struct NormalMap {
    u32 field00;
    u32 width, height;
    u32 field0C;
    u8* pixels;
    u32 field14;
    u32 size;
};
#endif

extern "C" void DCFlushRange(void* data, u32 size);

static inline f32 HeightAt(const TextureEntry* source, u32 x, u32 y) {
    u32 offset = TextureOffset(x, y, source->image->width, &heightBlock);
    const u8* data = static_cast<const u8*>(source->image->data);
    return data[offset] / 255.0f;
}

extern "C" void GenerateWaterNormalMap(NormalMap* self, const TextureEntry* source, f32 scale) {
    u32 x, y;
    u32 width = self->width;
    u32 height = self->height;
#ifdef AWL_HOST
    u8* pixels = self->data;
#else
    u8* pixels = self->pixels;
#endif
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            f32 h = HeightAt(source, x, y);
            f32 nextX = HeightAt(source, (x + 1) % width, y);
            f32 nextY = HeightAt(source, x, (y + 1) % height);
            Vec dx, dy, normal;
            dx.x = 1.0f;
            dx.y = scale * (h - nextX);
            dx.z = 0.0f;
            dy.x = 0.0f;
            dy.y = scale * (h - nextY);
            dy.z = 1.0f;
            PSVECCrossProduct(&dx, &dy, &normal);
            PSVECNormalize(&normal, &normal);
            if (normal.y < 0.0f) {
                normal.x = -normal.x;
                normal.y = -normal.y;
                normal.z = -normal.z;
            }
            u8 s = 128.0f + 127.0f * normal.x;
            u8 t = 128.0f + 127.0f * -normal.z;
            u8* texel = pixels + TextureOffset(x, y, width, &normalBlock);
            texel[0] = s;
            texel[1] = t;
        }
    }
    DCFlushRange(pixels, self->size);
}
