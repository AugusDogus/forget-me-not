#include "game/Curve.h"
#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Screen.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

// Blend between the previous and current weather states.
extern const f32 weatherBrightness[6] = {1.0f, 0.8f, 0.5f, 0.3f, 0.3f, 0.2f};
extern const f32 weatherFog[6] = {0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 1.0f};
extern const f32 weatherShade[6] = {1.0f, 1.0f, 0.25f, 0.0f, 0.0f, 0.0f};

namespace DayLight {
// Light angles are in degrees. Each point pairs its value with seconds after midnight.
// Repeated times switch the direction at dawn and dusk.
CurvePoint sunAngles[] = {
    {90.0f, 0.0f},     {180.0f, 18000.0f}, {180.0f, 19800.0f}, {0.0f, 19800.0f},
    {0.0f, 21600.0f},  {180.0f, 64800.0f}, {180.0f, 66600.0f}, {0.0f, 66600.0f},
    {0.0f, 68400.0f},  {90.0f, 86400.0f},
};

CurvePoint moonAngles[] = {
    {90.0f, 0.0f},      {165.0f, 18000.0f}, {15.0f, 21600.0f},
    {165.0f, 64800.0f}, {15.0f, 68400.0f}, {90.0f, 86400.0f},
};

CurvePoint moonAlpha[] = {
    {1.0f, 0.0f},     {1.0f, 16200.0f}, {0.0f, 18000.0f}, {0.0f, 21600.0f},
    {1.0f, 23400.0f}, {1.0f, 63000.0f}, {0.0f, 64800.0f}, {0.0f, 68400.0f},
    {1.0f, 70200.0f}, {1.0f, 86400.0f},
};

// A separate angle curve follows the ten alpha points.
CurvePoint dayAngles[] = {
    {90.0f, 0.0f}, {0.0f, 19800.0f}, {180.0f, 66600.0f}, {90.0f, 86400.0f},
};

const f32 pi = 3.141592653589793f;

struct WeatherBlend {
    s32 previous;
    s32 current;
    f32 fraction;
    s32 interval;
};

extern "C" {
const Vec* GetHorizontalCameraPosition(DayTimer*, Vec*);
void GetDayTimerWeatherSettings(DayTimer*, WeatherBlend*);
}

inline s32 Seconds() {
    GameClock* clock = GameClock::Instance();
    return clock->Second() + (clock->Minute() + clock->Hour() * 60) * 60;
}

inline f32 SunAngle() {
    f32 sun = 2.0f * pi * (Seconds() - 21600.0f) / 86400.0f;
    return sun >= pi ? sun - 2.0f * pi : sun;
}

inline f32 Interpolate(f32 time, f32 y0, f32 x0, f32 y1, f32 x1) {
    f32 span = x1 - x0;
    f32 delta = y1 - y0;
    f32 t = time - x0;
    if (span == 0.0f) {
        return y0;
    }
    return y0 + delta * t / span;
}

inline f32 DayCurve(const CurvePoint* points, u32 count, f32 time) {
    for (u32 i = 1; i < count; ++i) {
        if (time <= points[i].time) {
            return Interpolate(time, points[i - 1].value, points[i - 1].time, points[i].value,
                               points[i].time);
        }
    }
    return points[count - 1].value;
}

inline f32 Blend(DayTimer* timer, const f32* values) {
    WeatherBlend blend;
    GetDayTimerWeatherSettings(timer, &blend);
    f32 start = values[blend.previous];
    f32 result = start + blend.fraction * (values[blend.current] - start);
    if (result < 0.0f) {
        result = 0.0f;
    }
    if (result > 1.0f) {
        result = 1.0f;
    }
    return result;
}

extern "C" {
f32 CalculateSunLightAngle(DayTimer*) {
    s32 seconds = Seconds();
    return pi * DayCurve(sunAngles, 10, seconds) / 180.0f;
}

f32 CalculateMoonLightAngle(DayTimer*) {
    s32 seconds = Seconds();
    return pi * DayCurve(moonAngles, 6, seconds) / 180.0f;
}

void CalculateSkyOrbitPosition(DayTimer* timer, Vec* result, f32 angle, f32 distance) {
    Mtx tilt, rotation;
    Vec offset;
    PSMTXRotRad(rotation, 'y', -angle);
    PSMTXRotRad(tilt, 'z', -pi / 3.0f);
    offset.z = distance;
    offset.x = 0.0f;
    offset.y = 0.0f;
    PSMTXMultVec(rotation, &offset, &offset);
    PSMTXMultVec(tilt, &offset, &offset);
    GetHorizontalCameraPosition(timer, result);
    result->x += offset.x;
    result->y += offset.y;
    result->z += offset.z;
}

f32 CalculateWeatherBrightness(DayTimer* timer) {
    return Blend(timer, weatherBrightness);
}

f32 CalculateWeatherFog(DayTimer* timer) {
    return Blend(timer, weatherFog);
}

f32 CalculateDaylightStrength(DayTimer* timer) {
    GameClock* clock = GameClock::Instance();
    u32 hour = clock->Hour();
    f32 strength;
    if (hour >= 6 && hour < 18) {
        f32 fraction = (clock->Second() + clock->Minute() * 60) / 3600.0f;
        switch (hour) {
        case 6:
            strength = fraction;
            break;
        case 17:
            strength = 1.0f - fraction;
            break;
        default:
            strength = 1.0f;
            break;
        }
    } else {
        strength = 0.0f;
    }
    return strength * Blend(timer, weatherBrightness);
}

f32 CalculateMoonLightAlpha(DayTimer* timer) {
    s32 seconds = Seconds();
    f32 strength = DayCurve(moonAlpha, 10, seconds);
    return strength * Blend(timer, weatherBrightness);
}

f32 CalculateStarVisibility(DayTimer*) {
    f32 angle = pi + SunAngle();
    if (angle >= pi) {
        return 0.0f;
    }
    f32 half = pi / 2.0f;
    f32 distance = angle >= half ? angle - half : half - angle;
    f32 altitude = half - distance;
    if (altitude < pi / 12.0f) {
        return altitude / (pi / 12.0f);
    }
    return 1.0f;
}

f32 CalculateSunFlareFalloff(DayTimer*, const Vec* world, const Vec* screen) {
    GXRenderModeObj* mode = gScreen->mode;
#ifdef AWL_HOST
    // Reject points outside the flare radius before squaring pixel distances.
    const f32 dx = screen->x - awl::gx::display().width / 2;
    const f32 dy = screen->y - mode->efbHeight / 2;
    if (!(dx > -240.0f && dx < 240.0f && dy > -240.0f && dy < 240.0f)) return 0.0f;
    s32 x = dx;
    s32 y = dy;
#else
    s32 x = screen->x - mode->fbWidth / 2;
    s32 y = screen->y - mode->efbHeight / 2;
#endif
    f32 distance = SquareRoot(x * x + y * y);
    if (distance >= 240.0f) {
        return 0.0f;
    }
    f32 strength = 1.0f;
    strength = strength * (240.0f - distance) / 240.0f;
    if (world->y <= 0.0f) {
        return 0.0f;
    }
    return strength;
}

f32 CalculateWeatherShade(DayTimer* timer) {
    return Blend(timer, weatherShade);
}
}
} // namespace DayLight
