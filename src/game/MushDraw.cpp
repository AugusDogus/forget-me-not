#include "game/ScreenEffect.h"
#include "game/CaptureTexture.h"
#include "game/Curve.h"
#include "game/Screen.h"
#include "game/TevSetup.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

extern "C" {
void DrawMushRippleGrid(int left, int top, int width, int height, int frame, f32 amount);
}

const CurvePoint distortionCurve[] = {
    {0.0f, 0.0f}, {1.0f, 1.0f},
};

const CurvePoint mushBlurCurve[] = {
    {0.0f, 0.0f}, {0.0f, 2.0f}, {8.0f, 3.0f},
};

static inline void ApplyTexture(TevSetup& setup, GXTexCoordID coord, GXTexMapID map) {
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, map, GX_COLOR_NULL);
}

static inline void PrepareMush(GXTexObj* image) {
    GXTexCoordID coord;
    GXTexMapID map;
    gScreen->GetProjection();
    f32 projection[4][4];
    C_MTXOrtho(projection, 0.0f, 448.0f, 0.0f, 640.0f, 0.0f, 100.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    TevSetup setup(false);
    map = setup.Texture();
    coord = setup.Coord();
    GXLoadTexObj(image, map);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    ApplyTexture(setup, coord, map);
    setup.Apply();

    Mtx model;
    PSMTXIdentity(model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

s32 MushEffect::Draw(u32) {
    if (active) {
#ifdef AWL_HOST
        awl::gx::FullFrame viewport;
#endif
        texture->capture.Begin();
        texture->capture.Copy(texture->data, texture->x, texture->y, texture->width, texture->height,
                              texture->copyFormat, true);
        texture->capture.End();

        PrepareMush(&texture->texture);
        f32 amount = SampleCurve(distortionCurve, 2, frame / 30.0f);
        DrawMushRippleGrid(0, 0, 640, 448, frame, amount);
        int level = SampleCurve(mushBlurCurve, 3, frame / 30.0f);
        blur.Draw(level);
        ++frame;
    }
    return 0;
}
