#include "game/TevSetup.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"

extern "C" void PSMTXTrans(Mtx matrix, f32 x, f32 y, f32 z);

struct BlurFilter;

struct SampleOffset {
    int x, y;
};

SampleOffset blurOffsets[4] = {
    {-1, 0}, {1, 0}, {0, -1}, {0, 1},
};

extern "C" void ConfigureScreenBlurFilter(BlurFilter*, GXTexObj* texture, int width, int height) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    TevSetup setup(false);
    GXTexMapID map = setup.Texture();
    Mtx offset;
    Mtx position;
    GXTexCoordID coords[4];
    u32 matrices[4];
    int stageIndex;
    GXTevStageID stage;
    int sampleIndex;
    for (sampleIndex = 0; sampleIndex < 4; ++sampleIndex) {
        coords[sampleIndex] = setup.Coord();
        matrices[sampleIndex] = setup.Matrix();
        GXSetTexCoordGen(coords[sampleIndex], GX_TG_MTX2x4, GX_TG_TEX0, matrices[sampleIndex]);
        PSMTXTrans(offset, (1.0f / width) * blurOffsets[sampleIndex].x,
                   (1.0f / height) * blurOffsets[sampleIndex].y, 0.0f);
        GXLoadTexMtxImm(offset, matrices[sampleIndex], GX_MTX2x4);
    }
    GXLoadTexObj(texture, map);
    GXColor weight = {64, 64, 64, 255};
    GXSetTevColor(GX_TEVREG0, weight);
    for (stageIndex = 0; stageIndex < 4; ++stageIndex) {
        stage = setup.Stage();
        GXBool clamp = stageIndex >= 3 ? GX_TRUE : GX_FALSE;
        if (stageIndex == 0) {
            GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
            GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, clamp, GX_TEVPREV);
        } else {
            GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV);
            GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, clamp, GX_TEVPREV);
        }
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
        setup.Append(coords[stageIndex], map, GX_COLOR_NULL);
    }
    setup.Apply();
    PSMTXIdentity(position);
    GXLoadPosMtxImm(position, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}
