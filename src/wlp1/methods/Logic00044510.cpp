#include "dolphin/dvd.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "dolphin/gx/GXVert.h"

extern "C" {
extern BOOL movieReadPending;
extern s32 lbl_2_bss_FF8;
extern void (*movieReadWaitCallback)();
void CompleteMovieDvdRead(s32, DVDFileInfo*);

s32 ReadMovieFile(DVDFileInfo* file, void* data, s32 length, s32 offset) {
    movieReadPending = TRUE;
#ifdef AWL_HOST
    if (!DVDReadAsyncPrio(file, data, length, offset, CompleteMovieDvdRead, 2)) {
        movieReadPending = FALSE;
        return DVD_RESULT_FATAL_ERROR;
    }
#else
    DVDReadAsyncPrio(file, data, length, offset, CompleteMovieDvdRead, 2);
#endif
    while (movieReadPending) {
        if (movieReadWaitCallback) {
            movieReadWaitCallback();
        }
#ifdef AWL_HOST
        DVDGetDriveStatus();
#endif
    }
    return lbl_2_bss_FF8;
}

void GXSetNumChans(u8);

void SetupMovieYuvConversion(GXRenderModeObj*) {
    Mtx identity;
    GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetDispCopyGamma(GX_GM_1_0);
    GXSetNumChans(0);
    GXSetNumTexGens(2);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXInvalidateTexAll();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX0, GX_TEX_ST, GX_U16, 0);

    GXSetNumTevStages(4);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);

    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K1_A);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);

    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);

    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K2);

    GXColorS10 bias = {-90, 0, -114, 135};
    GXSetTevColorS10(GX_TEVREG0, bias);
    GXColor uScale = {0, 0, 226, 88};
    GXSetTevKColor(GX_KCOLOR0, uScale);
    GXColor vScale = {179, 0, 0, 182};
    GXSetTevKColor(GX_KCOLOR1, vScale);
    GXColor channels = {255, 0, 255, 128};
    GXSetTevKColor(GX_KCOLOR2, channels);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}
}

static inline void LoadMoviePlane(GXTexObj* texture, u8* data, u16 width, u16 height,
                                  GXTexMapID id) {
    GXInitTexObj(texture, data, width, height, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(texture, id);
}

extern "C" void DrawMovieYuvQuad(u8* y, u8* u, u8* v, s16 left, s16 top, s16 width, s16 height,
                           s16 drawWidth, s16 drawHeight) {
    GXTexObj yTexture;
    GXTexObj uTexture;
    GXTexObj vTexture;
    LoadMoviePlane(&yTexture, y, width, height, GX_TEXMAP0);
    LoadMoviePlane(&uTexture, u, width >> 1, height >> 1, GX_TEXMAP1);
    LoadMoviePlane(&vTexture, v, width >> 1, height >> 1, GX_TEXMAP2);

    GXBegin(GX_QUADS, GX_VTXFMT7, 4);
    GXPosition3s16(left, top, 0);
    GXTexCoord2u16(0, 0);
    GXPosition3s16(left + drawWidth, top, 0);
    GXTexCoord2u16(1, 0);
    GXPosition3s16(left + drawWidth, top + drawHeight, 0);
    GXTexCoord2u16(1, 1);
    GXPosition3s16(left, top + drawHeight, 0);
    GXTexCoord2u16(0, 1);
    GXEnd();
}
