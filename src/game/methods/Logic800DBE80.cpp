#include "dolphin/mtx.h"
#include "game/DayTimer.h"
#include "game/WeatherParticles.h"
#include "game/Random.h"
#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/TevSetup.h"
#include "dolphin/types.h"

static inline f32 RandomPosition(f32 min, f32 max, f32 factor) {
    s32 low;
    s32 high = static_cast<s32>(max * factor);
    low = static_cast<s32>(min * factor);
    return static_cast<s32>(low + NextRandom() % (high - low + 1)) / factor;
}

extern "C" {
u8 WrapWeatherCoordinate(f32*, f32, f32);
f32 GetDayTimerProgress(DayTimer*, s32, s32);

bool UpdateRainParticle(RainTask* self, Particle* drop) {
    ObjectDrop* rain;
    bool expired = false;
    drop->position.y -= 3.0f;
    rain = self->parent;
    Vec& min = rain->min;
    Vec& max = rain->max;
    WrapWeatherCoordinate(&drop->position.x, min.x, max.x);
    WrapWeatherCoordinate(&drop->position.z, min.z, max.z);
    if (WrapWeatherCoordinate(&drop->position.y, min.y - 4.5f, max.y)) {
        drop->position.x = RandomPosition(min.x, max.x, 1000.0f);
        drop->position.z = RandomPosition(min.z, max.z, 1000.0f);
        switch (static_cast<u8>(drop->phase)) {
        case Particle::Steady:
            break;
        case Particle::FadeIn:
            if (GetDayTimerProgress(gDayTimer, drop->start, rain->settings.duration) >= 1.0f) {
                drop->phase = Particle::Steady;
            }
            break;
        case Particle::FadeOut:
            if (GetDayTimerProgress(gDayTimer, drop->start, rain->settings.duration) >= 1.0f) {
                expired = true;
            }
            break;
        }
    }
    return expired;
}

void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
f32 GetEnvironmentBrightness(DayTimer*);

void SetupRainRendering(void*) {
    GXLoadPosMtxImm(gCamera->View(), GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);

    TevSetup setup(false);
    GXTevStageID stage;
    GXChannelID channel = setup.Color();
    GXSetChanCtrl(channel, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXColor color;
    color.r = color.g = color.b = static_cast<u8>(255.0f * GetEnvironmentBrightness(gDayTimer));
    color.a = 255;
    GXSetTevColor(GX_TEVREG0, color);

    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXTevSwapSel swap = static_cast<GXTevSwapSel>(setup.Register());
    GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    SetStageSwap(stage, swap, GX_TEV_SWAP0);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);
    setup.Apply();
    GXSetLineWidth(6, GX_TO_ZERO);
}

static const f32 rainDensity[] = {0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 1.0f};

u32 GetRainParticleCount(RainTask*, s32 index) {
    return static_cast<u32>(1000.0f * rainDensity[index]);
}
}
