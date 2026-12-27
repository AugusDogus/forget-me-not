#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

extern "C" {
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient,
                   GXColorSrc material, u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void GXSetCullMode(GXCullMode mode);
void GXSetNumChans(u8 count);
void BuildPerspectiveMatrix(f32 projection[4][4], f32 fovy, f32 aspect, f32 nearZ, f32 farZ);
extern f32 lbl_80315600[GX_PROJECTION_SZ];

s32 BeginPerspectiveDrawPass() {
    f32 projection[4][4];

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXGetProjectionv(lbl_80315600);
    BuildPerspectiveMatrix(projection, 30.2f, 4.0f / 3.0f, 1.0f, 10000.0f);
#ifdef AWL_HOST
    projection[0][0] /= awl::gx::display().scale();
#endif
    GXSetProjection(projection, GX_PERSPECTIVE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    return 0;
}

void BeginAgcDrawPass() {
    Mtx texture;

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    PSMTXIdentity(texture);
    GXLoadTexMtxImm(texture, GX_TEXMTX0, GX_MTX2x4);
}
}

#include "game/ScreenFade.h"

extern "C" {
u32 GetFrameClockMilliseconds();
s32 CancelScreenFade(ScreenFade*);

void BeginScreenFade(ScreenFade* fade, const GXColor* from, const GXColor* to, bool keep,
                     bool overlay, f32 seconds) {
    CancelScreenFade(fade);
    fade->start.r = from->r;
    fade->start.g = from->g;
    fade->start.b = from->b;
    fade->start.a = from->a;
    fade->target.r = to->r;
    fade->target.g = to->g;
    fade->target.b = to->b;
    fade->target.a = to->a;
    fade->phase = ScreenFade::Fading;
    fade->duration = 1000.0f * seconds;
    fade->startTime = GetFrameClockMilliseconds();
    fade->hold = keep;
    if (overlay) {
        fade->drawPriority = 0xDFFF;
        return;
    }
    fade->drawPriority = 0xCFFE;
}
}
