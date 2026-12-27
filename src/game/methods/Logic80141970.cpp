#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/DisplayList.h"
#include "game/Field.h"
#include "game/List.h"
#include "game/TevSetup.h"
#ifdef AWL_HOST
#include "game/WeatherParticles.h"
#endif

extern "C" {
GXTexObj lbl_802FC270;
Vec lbl_802FC290;
Vec snowSwayDirections[8];
f32 lbl_802FC2FC[8];
static GXTexObj activeTexture;
extern MtxPtr lbl_803493FC;
extern s32 snowSwayFrame;
f64 sin(f64);
f32 GetEnvironmentBrightness(DayTimer*);
void* TryAcquireDropDisplayList(void*);
u32 GetDropDisplayListSize(void*);
MtxPtr GetCameraView(Camera*);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void DCInvalidateRange(void*, u32);
void BeginDisplayListRecording(void*, u32);
u32 EndDisplayListRecording();
void DrawSnowflake(void*, void*);

static inline void SetupSnow(const GXColor& color) {
    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    u32 matrix = setup.Matrix();
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetTevColor(GX_TEVREG0, color);
    Mtx uv;
    PSMTXScale(uv, 0.0f, 0.0f, 0.0f);
    GXLoadTexMtxImm(uv, matrix, GX_MTX2x4);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, matrix);
    GXLoadTexObj(&activeTexture, map);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, map, GX_COLOR_NULL);
    setup.Apply();
}

#ifdef AWL_HOST
s32 SnowTask::Draw(u32) {
    void* buffer = TryAcquireDropDisplayList(region);
    u32 bytes = GetDropDisplayListSize(region);
#else
s32 DrawSnowflakes(void* self, u32) {
    void* buffer = TryAcquireDropDisplayList(Field<void*>(self, 0x68));
    u32 bytes = GetDropDisplayListSize(Field<void*>(self, 0x68));
#endif
    if (!buffer) {
        return 0;
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXColor color;
    f32 opacity = GetEnvironmentBrightness(gDayTimer);
    f32 alpha = 255.0f;
    f32 intensity = 255.0f * opacity;
    color.r = color.g = color.b = (u8)intensity;
    color.a = (u8)alpha;
    activeTexture = lbl_802FC270;
    lbl_803493FC = GetCameraView(gCamera);
    GXLoadPosMtxImm(lbl_803493FC, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);

    SetupSnow(color);

    if (++snowSwayFrame >= 60) {
        snowSwayFrame = 0;
    }
    for (s32 i = 0; i < 8; ++i) {
        f32 phase = snowSwayFrame / 60.0f + i / 8.0f;
        lbl_802FC2FC[i] = 0.1f * (f32)sin(6.2831855f * phase);
    }
    DCInvalidateRange(buffer, bytes);
    BeginDisplayListRecording(buffer, bytes);
#ifdef AWL_HOST
    for (Node* node = active.head.next; node != &active.tail; node = node->next) {
        DrawSnowflake(this, node->value);
    }
#else
    typedef ListNode<void> Node;
    for (Node* node = Field<Node*>(self, 0x20); node != &Field<Node>(self, 0x30);
         node = node->next) {
        DrawSnowflake(self, node->value);
    }
#endif
    u32 length = EndDisplayListRecording();
    GXCallDisplayList(buffer, length);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    return 0;
}
}
