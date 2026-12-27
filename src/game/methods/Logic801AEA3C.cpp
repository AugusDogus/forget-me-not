#include "game/DisplayObject.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTexture.h"
#include "dolphin/gx/GXTransform.h"

extern "C" {
extern GXTexObj* materialTextureSlots[8];
extern MtxPtr materialTextureMatrices[8];
extern u32 materialShaderOptions[8];
void ConfigureTileEdgeStage(TevSetup*);
void* GXGetTexObjUserData(const GXTexObj* obj);
void GXLoadTexObjPreLoaded(GXTexObj* obj, GXTexRegion* region, GXTexMapID id);

void ConfigureSolidShadowStage(f32 red, f32 green) {
    TevSetup setup(false);
    setup.Color();
    GXColor color;
    color.r = static_cast<u8>(128.0f * red);
    color.g = static_cast<u8>(128.0f * green);
    color.b = 0;
    color.a = 0;
    GXSetTevColor(GX_TEVREG0, color);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_HALF);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    setup.Apply();
}

static inline void AddTextureStage(TevSetup& setup, GXTexCoordID coord, GXTexMapID texture,
                                   GXTevSwapSel swap, GXTevOp op) {
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_HALF);
    GXSetTevColorOp(stage, op, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, swap);
    setup.Append(coord, texture, GX_COLOR_NULL);
    setup.Apply();
}

void ConfigureTexturedShadowStage(f32 amount) {
    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID texture = setup.Texture();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXColor color;
    u8 intensity = static_cast<u8>(128.0f * amount);
    color.r = intensity;
    color.g = intensity;
    color.b = 0;
    color.a = 0;
    GXSetTevColor(GX_TEVREG0, color);
    AddTextureStage(setup, coord, texture, swap, GX_TEV_SUB);
}

void ConfigureLampTextureStage() {
    TevSetup setup(false);
    GXTexCoordID coord;
    GXTexMapID texture = setup.Texture();
    coord = setup.Coord();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    const GXColor color = {255, 255, 255, 0};
    GXSetTevColor(GX_TEVREG0, color);
    AddTextureStage(setup, coord, texture, swap, GX_TEV_ADD);
}

static inline void LoadReceiverTexture(GXTexObj* object, GXTexMapID texture) {
    GXTexRegion* region = static_cast<GXTexRegion*>(GXGetTexObjUserData(object));
    if (region) {
        GXLoadTexObjPreLoaded(object, region, texture);
    } else {
        GXLoadTexObj(object, texture);
    }
}

static inline void LoadReceiverMatrix(u32 matrix) {
    Mtx transform;
    MtxPtr projection = materialTextureMatrices[0];
    PSMTXConcat(projection, GetDisplayMatrix(0), transform);
    GXLoadTexMtxImm(transform, matrix, GX_MTX3x4);
}

void ConfigureShadowReceiverMaterial(MaterialState* material) {
    TevSetup setup(false);
    setup.SetStage(1);
    setup.AddMaterial(material);
    GXTevStageID end = setup.Stage();
    setup.SetStage(0);
    if (materialShaderOptions[2] != 0) {
        ConfigureTileEdgeStage(&setup);
    }
    GXTexCoordID coord = setup.Coord();
    GXTexMapID texture = setup.Texture();
    u32 matrix = setup.Matrix();
    GXTevSwapSel swap;
    GXChannelID channel = setup.Color();
    swap = static_cast<GXTevSwapSel>(setup.Register());
    LoadReceiverTexture(materialTextureSlots[0], texture);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, matrix);
    LoadReceiverMatrix(matrix);
    GXTevStageID stage = setup.Stage();
    if (materialShaderOptions[1] == 0) {
        if (materialShaderOptions[0] == 0) {
            GXSetTevColorIn(stage, GX_CC_TEXA, GX_CC_TEXC, GX_CC_RASA, GX_CC_RASC);
            GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_BLUE);
        } else {
            GXSetTevColorIn(stage, GX_CC_TEXA, GX_CC_TEXC, GX_CC_RASA, GX_CC_RASC);
            GXSetTevSwapModeTable(swap, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_BLUE);
        }
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        SetStageSwap(stage, GX_TEV_SWAP0, swap);
    } else {
        GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
        GXSetTevAlphaIn(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevAlphaOp(stage, GX_TEV_SUB, GX_TB_SUBHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        SetStageSwap(stage, GX_TEV_SWAP0, swap);
    }
    setup.Append(coord, texture, channel);
    setup.SetStage(end);
    setup.Apply();
}
}
