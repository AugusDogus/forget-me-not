#include "game/ScreenFade.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient,
                   GXColorSrc material, u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
}

s32 ScreenFade::Draw(u32) {
#ifdef AWL_HOST
    awl::gx::FullFrame viewport;
#endif
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);

    Mtx identity;
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s16(-320, -240, 1);
    GXPosition3s16(320, -240, 1);
    GXPosition3s16(320, 480, 1);
    GXPosition3s16(-320, 480, 1);
    return 0;
}
