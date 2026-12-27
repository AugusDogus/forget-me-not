#include "dolphin/gx.h"
#ifdef AWL_HOST
#include "dolphin/gx/GXVert.h"
#endif
#include "dolphin/mtx.h"

extern "C" {
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void GXSetNumChans(u8);
void PSMTXTrans(Mtx, f32, f32, f32);

extern const u8 digTileCorners[4][3] __attribute__((aligned(32))) = {
    {0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1},
};
GXColor digTileColors[4] __attribute__((aligned(32))) = {
    {241, 245, 15, 243}, {241, 245, 15, 243}, {241, 245, 15, 243}, {241, 245, 15, 243},
};

static inline void PositionOutline(Mtx matrix, const Vec* point) {
    PSMTXTrans(matrix, point->x - 0.5f, 0.05f + point->y, point->z - 0.5f);
}

void DrawDigTileOutline(const Vec* point, MtxPtr view) {
    Mtx matrix;

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
#ifdef AWL_HOST
    AWLGXSetArray(GX_VA_POS, digTileCorners, sizeof(digTileCorners), sizeof(digTileCorners[0]));
    AWLGXSetArray(GX_VA_CLR0, digTileColors, sizeof(digTileColors), sizeof(GXColor));
#else
    GXSetArray(GX_VA_POS, digTileCorners, sizeof(digTileCorners[0]));
    GXSetArray(GX_VA_CLR0, digTileColors, sizeof(GXColor));
#endif
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_U8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    PositionOutline(matrix, point);
    PSMTXConcat(view, matrix, matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
#ifdef AWL_HOST
    for (u8 i = 0; i < 5; ++i) {
        GXWGFifo.u8 = i & 3;
        GXWGFifo.u8 = i & 3;
    }
#else
    *(s8*)0xCC008000 = 0;
    *(s8*)0xCC008000 = 0;
    *(s8*)0xCC008000 = 1;
    *(s8*)0xCC008000 = 1;
    *(s8*)0xCC008000 = 2;
    *(s8*)0xCC008000 = 2;
    *(s8*)0xCC008000 = 3;
    *(s8*)0xCC008000 = 3;
    *(s8*)0xCC008000 = 0;
    *(s8*)0xCC008000 = 0;
#endif
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}
}
