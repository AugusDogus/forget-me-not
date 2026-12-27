#include "game/DisplayObject.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"
#ifdef AWL_HOST
#include "dolphin/gx/GXGet.h"
#endif

static inline void SetStageInputs(GXTevStageID stage, GXTevColorArg color, GXTevAlphaArg b,
                                  GXTevAlphaArg c, GXTevAlphaArg d) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, color);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, b, c, d);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

extern "C" {
extern GXTexObj* materialTextureSlots[8];
extern MtxPtr materialTextureMatrices[8];
extern Mtx lbl_803179F0;
extern f32 lbl_803495B0;
extern f32 lbl_803495B4;
void* GXGetTexObjUserData(const GXTexObj*);
void GXLoadTexObjPreLoaded(GXTexObj*, GXTexRegion*, GXTexMapID);
void ApplyTevSetup(TevSetup*);
void ConfigureEraseMaterial(MaterialState*);
void AppendEraseMaskStage(TevSetup*, MaterialState*);

void ApplyEraseShader() {
    SetMaterialCallback(ConfigureEraseMaterial);
    SetStageCallback(AppendEraseMaskStage);
    materialTextureMatrices[7] = lbl_803179F0;
}

void ConfigureEraseMaterial(MaterialState* material) {
    TevSetup setup(false);
    setup.AddMaterial(material);
    AppendEraseMaskStage(&setup, material);
}

void AppendEraseMaskStage(TevSetup* setup, MaterialState*) {
    GXTevStageID stage;
    GXTexObj* texture;
    GXTexCoordID coord = setup->Coord();
    GXTexMapID map = setup->Texture();
    u32 matrix = setup->Matrix();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup->Register());

    texture = materialTextureSlots[7];
    GXTexRegion* region = static_cast<GXTexRegion*>(GXGetTexObjUserData(texture));
    if (region) {
        GXLoadTexObjPreLoaded(texture, region, map);
    } else {
        GXLoadTexObj(texture, map);
    }

    GXSetTexCoordGen(coord, GX_TG_MTX3x4, GX_TG_POS, matrix);
#ifndef AWL_HOST
    SetTexCoordScale(coord, lbl_803495B0, lbl_803495B4);
#endif
    Mtx projection;
    MtxPtr view = materialTextureMatrices[7];
    PSMTXConcat(view, GetDisplayMatrix(0), projection);
#ifdef AWL_HOST
    // Aurora samples direct textures in normalized coordinates. Project the
    // repeating erase mask at one texel per screen pixel, as GX's scale does.
    PSMTXScaleApply(projection, projection, lbl_803495B0 / GXGetTexObjWidth(texture),
                    lbl_803495B4 / GXGetTexObjHeight(texture), 1.0f);
#endif
    GXLoadTexMtxImm(projection, matrix, GX_MTX3x4);

    stage = setup->Stage();
    SetStageInputs(stage, GX_CC_CPREV, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    SetStageSwap(stage, GX_TEV_SWAP0, swap);
    setup->Append(coord, map, GX_COLOR_NULL);
    ApplyTevSetup(setup);
}

void ConfigureSolidColorMaterial(MaterialState*) {
    TevSetup setup(false);
    GXTevStageID stage;
    GXChannelID channel = setup.Color();
    stage = setup.Stage();
    SetStageInputs(stage, GX_CC_C0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);
    ApplyTevSetup(&setup);
}

void ConfigureWaterTintMaterial(MaterialState*) {
    TevSetup setup(false);
    GXTevStageID stage;
    GXChannelID channel = setup.Color();
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    stage = setup.Stage();
    SetStageInputs(stage, GX_CC_C0, GX_CA_A0, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
    SetStageSwap(stage, swap, swap);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);
    ApplyTevSetup(&setup);
}
}
