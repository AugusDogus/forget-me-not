#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/SkyTasks.h"
#include "game/WeatherParticles.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXPixel.h"
#include "game/Screen.h"
#include "dolphin/mtx.h"
#include "game/Directions.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

struct Billboard {
    Billboard();
    ~Billboard();

    int mode;
    Vec position, rotation, scale;
    f32 bounds[4];
    GXColor color;
    GXTexObj texture;
    f32 uv[4];
};

struct SkySprite : Billboard {
    void SetCenter(f32 x, f32 y, f32 z) {
        position.x = x;
        position.y = y;
        position.z = z;
    }

    void SetRect(f32 left, f32 right, f32 top, f32 bottom);
    void Draw(MtxPtr view, void* texture);
};

static SkySprite skySprite;

struct PreloadGroups;
extern "C" {
void GXGetViewportv(f32* viewport);
void GXProject(f32 x, f32 y, f32 z, const Mtx view, const f32* projection, const f32* viewport,
               f32* screenX, f32* screenY, f32* depth);
f32 skyDistance = 450.0f;
#ifdef AWL_HOST
// GYWEE9 lbl_8034ABA0 is shared with the 30-frame visibility scale.
extern const f32 sunRadius = 30.0f;
#else
extern const f32 sunRadius;
#endif
extern const f32 moonRadius;
extern PreloadGroups* gPreloadManager;
void CalculateSkyOrbitPosition(DayTimer*, Vec*, f32, f32);
f32 CalculateWeatherBrightness(DayTimer*);
f32 CalculateSunFlareFalloff(DayTimer*, const Vec*, const Vec*);
f32 CalculateWeatherShade(DayTimer*);
void* GetPreloadedTexture(PreloadGroups*, s32, s32);
}

template <class T> static inline void ReleasePass(T*& pass) {
    delete pass;
    pass = 0;
}

SunTask::~SunTask() {
    ReleasePass(beginOverlay);
    ReleasePass(endOverlay);
    ReleasePass(sunRays);
    ReleasePass(sunFlare);
    ReleasePass(sunGlare);
    ReleasePass(moonGlow);
}

s32 SunTask::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(beginOverlay, 0x8201);
    gTasks->DrawQueue::Register(endOverlay, 0x8601);
    s32 time = gDayTimer->Seconds();
    if (time < 21600.0f || time >= 64800.0f) {
        return 0;
    }
    gTasks->DrawQueue::Register(this, 0x1004);
    sunRays->Reset();
    gTasks->DrawQueue::Register(sunRays, 0x8301);
    sunFlare->Reset();
    gTasks->DrawQueue::Register(sunFlare, 0x8401);
    sunGlare->Reset();
    gTasks->DrawQueue::Register(sunGlare, 0x8501);
    sunRays->Advance();
    return 0;
}

static inline bool ProjectSkyPoint(const Vec& world, Vec& screen) {
    f32 projection[7];
    f32 viewport[6];
    GXGetProjectionv(projection);
    GXGetViewportv(viewport);
    GXProject(world.x, world.y, world.z, gCamera->View(), projection, viewport, &screen.x,
              &screen.y, &screen.z);
#ifdef AWL_HOST
    // During a camera cut the sky point can lie on the projection plane.
    // Both the flare and the depth sample need integer pixel coordinates.
    if (!__builtin_isfinite(screen.z) || !(screen.x >= -2147483648.0f && screen.x < 2147483648.0f &&
                                           screen.y >= -2147483648.0f && screen.y < 2147483648.0f))
        return false;
#endif
    if (screen.z > 1.0)
        return false;
    return true;
}

s32 SunTask::Draw(u32) {
    Vec position, screen;
    CalculateSkyOrbitPosition(gDayTimer, &position, gDayTimer->SunAngle(), skyDistance);
    bool visible = ProjectSkyPoint(position, screen);
    f32 intensity, center, shade;
#ifndef __MWERKS__
    // Retail scales an unset intensity when hidden, then skips all uses of the result.
    intensity = 0.0f;
#endif
    if (visible) {
        intensity = CalculateWeatherBrightness(gDayTimer);
        center = CalculateSunFlareFalloff(gDayTimer, &position, &screen);
        shade = CalculateWeatherShade(gDayTimer);
        DrawSun(&position, intensity);
    }
    visibility.Advance(visible, sample);
    f32 amount = visibility.value / 30.0f;
    intensity *= amount;
    if (visible) {
        sunRays->Set(&screen, intensity * shade);
        intensity = shade * (intensity * center);
        sunFlare->Set(&screen, intensity);
        if (intensity > 0.5f)
            intensity = 0.5f;
        sunGlare->Set(intensity);
    }
    if (visible)
        sample.Submit(screen.x, screen.y);
    return 0;
}

void SunTask::DrawSun(Vec* position, f32 intensity) {
    s32 alpha = 255.0f * intensity;
    if (alpha > 255)
        alpha = 255;
    skySprite.SetCenter(position->x, position->y, position->z);
    const f32 size = sunRadius;
    skySprite.SetRect(-size, size, size, -size);
    skySprite.color.r = 255;
    skySprite.color.g = 255;
    skySprite.color.b = 255;
    skySprite.color.a = alpha;
    void* texture = GetPreloadedTexture(gPreloadManager, 4, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    skySprite.Draw(gCamera->View(), texture);
}

MoonTask::MoonTask() : visibility(10) {
    frame = 0;
}

MoonTask::~MoonTask() {}

s32 MoonTask::BeginUpdate(u32) {
    s32 time = gDayTimer->Seconds();
    if (time >= 21600.0f && time < 64800.0f) {
        return 0;
    }
    gTasks->DrawQueue::Register(this, 0x1004);
    moonGlow->Reset();
    gTasks->DrawQueue::Register(moonGlow, 0x8581);
    frame = (frame + 1) % 10;
    return 0;
}

s32 MoonTask::Draw(u32) {
    Vec position, screen;
    f32 angle = gDayTimer->SunAngle();
    CalculateSkyOrbitPosition(gDayTimer, &position, 3.141592653589793f + angle, skyDistance);
    bool visible = ProjectSkyPoint(position, screen);
    if (visible)
        DrawMoon(&position);
    visibility.Advance(visible, sample);
    f32 amount = visibility.value / 10.0f;
    f32 shade = CalculateWeatherShade(gDayTimer);
    if (visible)
        moonGlow->Set(&screen, amount * shade);
    if (visible)
        sample.Submit(screen.x, screen.y);
    return 0;
}

void MoonTask::DrawMoon(Vec* position) {
    GameClock* clock = gClock;
    u32 phase = (clock->Day() + 10 + clock->Hour() / 12) % 10;
    skySprite.position.x = position->x;
    skySprite.position.y = position->y;
    skySprite.position.z = position->z;
    const f32 size = moonRadius;
    skySprite.SetRect(-size, size, size, -size);
    skySprite.color.r = 255;
    skySprite.color.g = 255;
    skySprite.color.b = 255;
    skySprite.color.a = 255;
    void* texture = GetPreloadedTexture(gPreloadManager, 5, phase);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    skySprite.Draw(gCamera->View(), texture);
}

s32 EndSkyOverlay::Draw(u32) {
    gScreen->SetProjection();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    return 0;
}

s32 BeginSkyOverlay::Draw(u32) {
#ifdef AWL_HOST
    u32 width = awl::gx::display().width;
#else
    u32 width = gScreen->mode->fbWidth;
#endif
    u32 height = gScreen->mode->efbHeight;
    gScreen->GetProjection();
    f32 projection[4][4];
    C_MTXOrtho(projection, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    return 0;
}

CloudTask::CloudTask() {
    cloudPool.Allocate(50);
    refresh = true;
    wind = origin;
}
