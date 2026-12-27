#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/DayTimer.h"
#include "game/WeatherParticles.h"
#include "game/TevSetup.h"
#include "game/VectorMath.h"

struct PreloadGroups;

struct CloudTexture {
    u8 data[0x14];
    GXTexObj object;
};

struct CloudUV {
    f32 s, t;
};

union SkyColor {
    u32 value;
    GXColor color;
};

static inline int ColorByte(int value) {
    if (value < 0) {
        value = 0;
    } else if (value > 255) {
        value = 255;
    }
    return value;
}

static inline f32 DistanceXZ(f32 x, f32 z) {
    return SquareRoot(x * x + z * z);
}

extern "C" f32 cloudRadius;

static inline f32 CloudHeight(f32 x, f32 z) {
    f32 center = cloudRadius - 500.0f;
    f32 distance = DistanceXZ(x, z);
    f32 h = cloudRadius * cloudRadius - distance * distance;
    if (h < 0.0f) {
        h = 0.0f;
    } else {
        h = SquareRoot(h);
    }
    h -= center;
    return h;
}

extern "C" {
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void PSMTXMultVecArray(const Mtx, const Vec*, Vec*, u32);
f32 GetDayTimerProgress(DayTimer*, s32, s32);
u32 GetEnvironmentAmbientColor(DayTimer*);
u32 GetEnvironmentSunlightColor(DayTimer*);
f32 GetEnvironmentBrightness(DayTimer*);
f32 CalculateWeatherShade(DayTimer*);
CloudTexture* GetPreloadedTexture(PreloadGroups*, s32, s32);
void BindPreloadedTexture(CloudTexture*, GXTexMapID);
f32 GetCloudBaseSize(void*, s32);
f32 InterpolateRangeValue(f32, f32, f32, f32, f32);
s32 GetAsciiKeyFlag(u8);
extern PreloadGroups* gPreloadManager;
static const Vec cloudCorners[4] = {
    {-0.5f, 0.0f, -0.5f}, {0.5f, 0.0f, -0.5f},
    {0.5f, 0.0f, 0.5f}, {-0.5f, 0.0f, 0.5f},
};
static const CloudUV cloudUVs[4] = {
    {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f},
};
static Vec transformedCloudCorners[4];

void DrawCloudParticle(CloudTask* self, const Particle* cloud) {
    f32 t = GetDayTimerProgress(gDayTimer, cloud->start, self->settings.duration);
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    f32 opacity;
    switch (static_cast<Particle::Phase>(cloud->phase)) {
    case Particle::FadeIn:
        opacity = t;
        break;
    case Particle::FadeOut:
        opacity = 1.0f - t;
        break;
    case Particle::Steady:
        opacity = 1.0f;
        break;
    }

    f32 x = cloud->position.x;
    f32 z = cloud->position.z;
    f32 distance = SquareRoot(x * x + z * z);
    f32 fade;
    if (distance >= 2400.0f) {
        fade = 0.0f;
    } else if (distance >= 2000.0f) {
        fade = 1.0f - (distance - 2000.0f) / 400.0f;
    } else {
        fade = 1.0f;
    }
    f32 brightness;
    f32 alpha = opacity * fade;

    SkyColor first, second;
    first.value = GetEnvironmentAmbientColor(gDayTimer);
    second.value = GetEnvironmentSunlightColor(gDayTimer);
    GetEnvironmentBrightness(gDayTimer);
    f32 shade = CalculateWeatherShade(gDayTimer);
    int sum = first.color.r + first.color.g + first.color.b + second.color.r + second.color.g +
              second.color.b;
    brightness = 255.0f * ((sum / 3) / 255.0f);
    GXColor color;
    color.r = color.g = color.b = ColorByte(brightness);
    color.a = ColorByte(255.0f * alpha);
    GXSetTevColor(GX_TEVREG0, color);
    color.r = color.g = color.b = ColorByte(brightness * shade);
    color.a = ColorByte(255.0f * alpha);
    GXSetTevColor(GX_TEVREG1, color);

    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    CloudTexture* texture = GetPreloadedTexture(gPreloadManager, 3, cloud->texture);
    BindPreloadedTexture(texture, map);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_C1, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, map, GX_COLOR_NULL);
    setup.Apply();

    f32 length =
        InterpolateRangeValue(GetCloudBaseSize(self, self->settings.start),
                    GetCloudBaseSize(self, self->settings.end), 0.0f, 1.0f, self->settings.offset);
    f32 size = (cloud->opacity + 255) * length / 255.0f;

    u16 width = GXGetTexObjWidth(&texture->object);
    u16 height = GXGetTexObjHeight(&texture->object);
    Mtx matrix;
    PSMTXScale(matrix, size, 0.0f, size * height / width);
    PSMTXConcat(self->rotation, matrix, matrix);
    PSMTXTransApply(matrix, matrix, cloud->position.x, cloud->position.y, cloud->position.z);
    PSMTXMultVecArray(matrix, cloudCorners, transformedCloudCorners, 4);

    f32 originalRadius = cloudRadius;
    for (int i = 0; i < 4; ++i) {
        Vec& vertex = transformedCloudCorners[i];
        vertex.y = CloudHeight(vertex.x, vertex.z);
    }
    cloudRadius = originalRadius;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (int i = 3; i >= 0; --i) {
        GXWGFifo.f32 = transformedCloudCorners[i].x;
        GXWGFifo.f32 = transformedCloudCorners[i].y;
        GXWGFifo.f32 = transformedCloudCorners[i].z;
        GXWGFifo.f32 = cloudUVs[i].s;
        GXWGFifo.f32 = cloudUVs[i].t;
    }
    if (GetAsciiKeyFlag(0x6D)) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        for (int i = 0; i < 4; ++i) {
            GXWGFifo.f32 = transformedCloudCorners[i].x;
            GXWGFifo.f32 = -transformedCloudCorners[i].y;
            GXWGFifo.f32 = transformedCloudCorners[i].z;
            GXWGFifo.f32 = cloudUVs[i].s;
            GXWGFifo.f32 = cloudUVs[i].t;
        }
    }
}
}
