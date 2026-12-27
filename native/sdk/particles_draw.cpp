#include "sdk/particles_hal.h"
#include "sdk/math_runtime.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/os.h"

#include <cmath>
#include <cstring>

extern "C" {
extern u8 lbl_80348FC0;
void GXSetCullMode(GXCullMode);
void GXSetNumChans(u8 count);
void GXSetChanAmbColor(GXChannelID, GXColor);
void GXSetChanMatColor(GXChannelID, GXColor);
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
}

namespace {
using Vec3 = Vec;
using HSD_PSTexGroup = HSD_psTexGroup;
using HSD_PSFormGroup = HSD_psFormGroup;
constexpr int PS_NUM_LINK = 16;
struct HSD_Tlut {
    void* lut;
    GXTlutFmt fmt;
    u32 tlut_name;
    u16 n_entries;
};

// The game owns the light manager and supplies no HAL light or fog objects.
struct HSD_Fog;
struct HSD_LObj { GXColor color; };
HSD_LObj* HSD_LObjGetActiveByID(int) { return nullptr; }
u32 HSD_LObjGetLightMaskDiffuse() { return 0; }
u32 HSD_LObjGetLightMaskAttnFunc() { return 0; }

void HSD_MulColor(const GXColor* a, const GXColor* b, GXColor* out) {
    const auto mul = [](u8 x, u8 y) { return static_cast<u8>((x * y + 127) / 255); };
    *out = {mul(a->r, b->r), mul(a->g, b->g), mul(a->b, b->b), mul(a->a, b->a)};
}

void HSD_FogSet(HSD_Fog*) {
    GXSetFog(GX_FOG_NONE, 0, 1, 0, 1, {});
}

void HSD_MtxGetRotationMtx(Mtx m, Mtx out, char first, char second) {
    HSD_ASSERT("psdisp.c", __LINE__, first == 'z' && second == 'x');
    Vec z{m[0][2], m[1][2], m[2][2]}, x{m[0][0], m[1][0], m[2][0]}, y{};
    PSVECNormalize(&z, &z);
    PSVECNormalize(&x, &x);
    PSVECCrossProduct(&z, &x, &y);
    PSVECCrossProduct(&y, &z, &x);
    Mtx rotation = {{x.x, y.x, z.x, 0}, {x.y, y.y, z.y, 0}, {x.z, y.z, z.z, 0}};
    PSMTXCopy(rotation, out);
}

void GXTexCoord1x8(u8 index) {
    GXWGFifo.u8 = index;
}

void setAlphaCompare(int first, u8 a, int op, int second, u8 b) {
    GXSetAlphaCompare(static_cast<GXCompare>(first), a, static_cast<GXAlphaOp>(op),
                      static_cast<GXCompare>(second), b);
}

float atan2fInline(float y, float x) { return static_cast<float>(AwlGameAtan2(y, x)); }

#define PS_INLINE static inline
#define HSD_FILE_NAME "psdisp.c"
#define HSD_ASSERT_IN HSD_ASSERT
#define ASSERTMSGLINE(line, condition, msg) HSD_ASSERT("mtx.c", line, condition)
#define ATTRIBUTE_ALIGN(n) __attribute__((aligned(n)))
#define Sin AwlGameSin
#define Cos AwlGameCos
#define sinf(x) static_cast<float>(AwlGameSin(x))
#define cosf(x) static_cast<float>(AwlGameCos(x))
#define tanf(x) static_cast<float>(AwlGameTan(x))
#define sqrtf AwlGameSqrtf
#define PSMTXRotAxisRad C_MTXRotAxisRad
#define C_VECNormalize PSVECNormalize
#define GC_MADD(a,b,c) __builtin_fmaf(a, b, c)
#define GC_MSUB(a,b,c) __builtin_fmaf(a, b, -(c))
#define gc_ptr32(type) void*
#define GC_PTR(type, value) reinterpret_cast<type>(value)
#define GC_BE32(value) (value)
#define GC_BEF32(value) (value)
#define psFrameNum lbl_80348FC0
#define psFormGroupArray psFormBanks
#define psTexGroupArray psTexBanks
#define HSD_StateInvalidate(mask) psSetupTevInvalidState()
#define GXSetAlphaCompare setAlphaCompare
#define psDispParticles renderParticles
#include "particles/display.inc"
#undef psDispParticles
} // namespace

extern "C" void psDispParticles(u32 mask, u32 pass) {
    renderParticles(mask, pass);
}
