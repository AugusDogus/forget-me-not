#include "game/TevSetup.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

struct FadeOverlay {};
static FadeOverlay fadeOverlay;

class Screen;

extern "C" {
void GXClearVtxDesc();
void GXSetVtxAttrFmt(GXVtxFmt, GXAttr, GXCompCnt, GXCompType, u8);
void GXSetVtxDesc(GXAttr, GXAttrType);
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void GetProjection__6ScreenFv(Screen*);
void SetProjection__6ScreenFv(Screen*);
void DrawBlackoutBands(FadeOverlay*, s32);
void ConstructTevSetup(void*, bool);
void AppendTevStageOrder(void*, GXTexCoordID, GXTexMapID, GXChannelID);
GXTevStageID GetTevStageIndex(const void*);
GXChannelID ReserveTevColorChannel(void*);
void ApplyTevSetup(void*);
void ConfigureMaterialTevStage(GXTevStageID, int);
void BuildOrthographicMatrix(f32[4][4], f32, f32, f32, f32, f32, f32);
extern Screen* gScreenAlias;

void DrawBlackoutOverlay(f32 progress) {
#ifdef AWL_HOST
    awl::gx::FullFrame viewport;
#endif
    u32 setup[sizeof(TevSetup) / sizeof(u32)];
    Mtx model;
    f32 projection[4][4];

    GetProjection__6ScreenFv(gScreenAlias);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    BuildOrthographicMatrix(projection, 0.0f, 448.0f, 0.0f, 640.0f, 0.0f, 100.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    ConstructTevSetup(setup, false);
    GXChannelID channel = ReserveTevColorChannel(setup);
    GXSetChanCtrl(channel, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    ConfigureMaterialTevStage(GetTevStageIndex(setup), 5);
    AppendTevStageOrder(setup, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);
    ApplyTevSetup(setup);
    PSMTXIdentity(model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    DrawBlackoutBands(&fadeOverlay, s32(352.0f * progress));
    SetProjection__6ScreenFv(gScreenAlias);
}
}
