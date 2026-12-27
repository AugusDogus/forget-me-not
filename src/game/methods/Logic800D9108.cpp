#include "game/Preload.h"
#include "game/Screen.h"
#include "game/SkyTasks.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void GXSetChanMatColor(GXChannelID, GXColor);
#ifdef AWL_HOST
// GYWEE9 lbl_8034ABD4 is shared with SunRays::Tip.
extern const f32 moonGlowRadius = 60.0f;
#else
extern const f32 moonGlowRadius;
#endif
extern const f32 moonRadius = 15.0f;
static const s32 flareOffsets[13] = {
    -111, 84, 93, 100, 136, 168, 216, 239, 245, 252, 283, 341, 392,
};
}

static inline void BeginSkyQuad(Mtx matrix) {
    PSMTXIdentity(matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
}

static inline void TextureSkyQuad(Mtx matrix) {
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    GXLoadTexMtxImm(matrix, GX_TEXMTX0, GX_MTX2x4);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
}

void SunFlare::Reset() {
    enabled = false;
}

void SunFlare::Set(const Vec* center, f32 amount) {
    if (amount > 0.0f) {
        enabled = true;
        position.x = center->x;
        position.y = center->y;
        position.z = center->z;
        strength = amount;
    }
}

s32 SunFlare::Draw(u32) {
    if (!enabled)
        return 0;
    if (strength <= 0.0f)
        return 0;
#ifdef AWL_HOST
    u16 centerX = awl::gx::display().width / 2;
#else
    u16 centerX = gScreen->mode->fbWidth / 2;
#endif
    u16 centerY = gScreen->mode->efbHeight / 2;
    f32 dx = centerX - position.x;
    f32 dy = centerY - position.y;
    Mtx matrix;
    BeginSkyQuad(matrix);
    GXColor color;
    color.a = 255;
    color.r = color.g = color.b = 255.0f * strength;
    GXSetChanMatColor(GX_COLOR0A0, color);
    TextureSkyQuad(matrix);
    for (u32 i = 0; i < 13; ++i) {
        f32 x = centerX + dx * (flareOffsets[i] - 168) / 168.0f;
        f32 y = centerY + dy * (flareOffsets[i] - 168) / 168.0f;
        PreloadTexture* texture = GetPreloadedTexture(gPreloadManager, 4, i + 1);
        BindPreloadedTexture(texture, GX_TEXMAP0);
        int width = GXGetTexObjWidth(&texture->texture);
        int height = GXGetTexObjHeight(&texture->texture);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        f32 right, top, left;
        left = x - width;
        top = y - height;
        GXPosition2f32(left, top);
        GXTexCoord2f32(0.0f, 0.0f);
        right = x + width;
        GXPosition2f32(right, top);
        GXTexCoord2f32(2.0f, 0.0f);
        GXPosition2f32(right, y + height);
        GXTexCoord2f32(2.0f, 2.0f);
        GXPosition2f32(left, y + height);
        GXTexCoord2f32(0.0f, 2.0f);
        GXEnd();
    }
    return 0;
}

void SunGlare::Reset() {
    enabled = false;
}

void SunGlare::Set(f32 amount) {
    if (amount > 0.0f) {
        enabled = true;
        strength = amount;
    }
}

s32 SunGlare::Draw(u32) {
    if (!enabled)
        return 0;
    if (strength <= 0.0f)
        return 0;
    Mtx matrix;
    BeginSkyQuad(matrix);
    GXColor color;
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = 255.0f * strength;
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    SetStageSwap(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
#ifdef AWL_HOST
    u32 width = awl::gx::display().width;
#else
    u32 width = gScreen->mode->fbWidth;
#endif
    u32 height = gScreen->mode->efbHeight;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(0.0f, 0.0f);
    GXPosition2f32(width, 0.0f);
    GXPosition2f32(width, height);
    GXPosition2f32(0.0f, height);
    GXEnd();
    return 0;
}

void MoonGlow::Reset() {
    enabled = false;
}

void MoonGlow::Set(const Vec* center, f32 amount) {
    if (amount > 0.0f) {
        enabled = true;
        position.x = center->x;
        position.y = center->y;
        position.z = center->z;
        strength = amount;
    }
}

s32 MoonGlow::Draw(u32) {
    if (!enabled)
        return 0;
    f32 amount = 0.1f * strength;
    Mtx matrix;
    BeginSkyQuad(matrix);
    GXColor color;
    color.a = 255;
    color.r = color.g = color.b = 255.0f * amount;
    GXSetChanMatColor(GX_COLOR0A0, color);
    TextureSkyQuad(matrix);
    BindPreloadedTexture(GetPreloadedTexture(gPreloadManager, 5, 10), GX_TEXMAP0);
    f32 x = position.x;
    f32 y = position.y;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    f32 bottom, right, top, left;
    left = x - moonGlowRadius;
    top = y - moonGlowRadius;
    right = x + moonGlowRadius;
    bottom = y + moonGlowRadius;
    GXPosition2f32(left, top);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2f32(right, top);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition2f32(right, bottom);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition2f32(left, bottom);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
    return 0;
}
