#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/SkyTasks.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"

extern "C" {
void GXSetNumChans(u8);
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void PSMTXTrans(Mtx, f32, f32, f32);
double sin(double);
double cos(double);
f32 rayStrength[4] = {0.7f, 1.0f, 0.6f, 0.3f};
}

static const f32 Tau = 6.283185307179586f;

static const f32 RandomScale = 1000.0f;

static inline s32 RandomScaled(f32 minimum, f32 maximum, f32 scale = RandomScale) {
    s32 low;
    s32 high = static_cast<s32>(maximum * scale);
    low = static_cast<s32>(minimum * scale);
    return static_cast<s32>(low + NextRandom() % (high - low + 1));
}

static inline f32 RandomRange(f32 minimum, f32 maximum, f32 scale = RandomScale) {
    return RandomScaled(minimum, maximum, scale) / scale;
}

SunRays::SunRays() {
    u32 season = gClock->Season();
    f32 spacing = Tau / Count;
    for (s32 i = 0; i < Count; ++i) {
        Ray& ray = rays[i];
        s32 jitter = RandomScaled(-spacing / 2.0f, spacing / 2.0f);
        f32 base = spacing * i;
        f32 delta = jitter / RandomScale;
        ray.angle = base + delta;
        ray.length = RandomRange(0.5f, 1.0f);
        ray.phase = RandomRange(0.0f, 1.0f);
        ray.length *= rayStrength[season];
    }
    frame = 0;
}

void SunRays::Reset() {
    enabled = false;
}

void SunRays::Set(const Vec* center, f32 amount) {
    if (amount > 0.0f) {
        enabled = true;
        position.x = center->x;
        position.y = center->y;
        position.z = center->z;
        strength = amount;
    }
}

void SunRays::Advance() {
    frame = (frame + 1) % 40;
}

static inline void EmitRayVertex(f32 x, f32 y, u8 intensity) {
    GXPosition2f32(x, y);
    GXWGFifo.u8 = intensity;
    GXWGFifo.u8 = intensity;
    GXWGFifo.u8 = intensity;
}

s32 SunRays::Draw(u32) {
    if (!enabled)
        return 0;
    Mtx matrix;
    PSMTXTrans(matrix, position.x, position.y, 0.0f);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    s32 i;
    int intensity = 255.0f * strength;
    if (intensity < 0)
        intensity = 0;
    GXBegin(GX_QUADS, GX_VTXFMT0, Count * 4);
    for (i = 0; i < Count; ++i) {
        Vec vertex;
        Base(&vertex, i, -Tau / 4);
        EmitRayVertex(vertex.x, vertex.y, 0);
        Tip(&vertex, i);
        EmitRayVertex(vertex.x, vertex.y, 0);
        Base(&vertex, i, Tau / 4);
        EmitRayVertex(vertex.x, vertex.y, intensity);
        EmitRayVertex(0.0f, 0.0f, 0);
    }
    GXEnd();
    return 0;
}

void SunRays::Tip(Vec* point, s32 index) {
    Ray& ray = At(index % Count);
    f32 angle = Tau * ray.angle;
    f32 wave = static_cast<f32>(sin(Tau * (ray.phase + frame / 40.0f)));
    f32 half = 0.5f;
    f32 radius = 60.0f;
    f32 weight = ray.length;
    f32 pulse = half + wave / 2.0f;
    f32 length = radius + radius * (weight * (half + half * pulse));
    point->x = length * static_cast<f32>(cos(angle));
    point->y = length * static_cast<f32>(sin(angle));
    point->z = 0.0f;
}

void SunRays::Base(Vec* point, s32 index, f32 offset) {
    Ray& ray = At(index % Count);
    f32 angle = offset + Tau * ray.angle;
    point->x = 2.0f * static_cast<f32>(cos(angle));
    point->y = 2.0f * static_cast<f32>(sin(angle));
    point->z = 0.0f;
}
