#include "game/FrameEvents.h"
#include "game/Weather.h"

extern "C" {
void GetWeatherTransition(Weather*, s32* from, s32* to, f32* blend);
bool IsWeatherGroupInMask(u32 mask, s32 index);
}

static inline s32 WeatherGroup(s32 state) {
    switch (state) {
    default:
        return 0;
    case 3:
    case 5:
        return 1;
    case 4:
        return 2;
    }
}

extern "C" bool MatchesEventWeather(u32 mask, u32 stable) {
    Weather* weather = gWeather;
    if (stable) {
        s32 from, to;
        f32 blend;
        GetWeatherTransition(weather, &from, &to, &blend);
        if (0.0f != blend && WeatherGroup(from) != WeatherGroup(to)) {
            return false;
        }
    }
    return IsWeatherGroupInMask(mask, WeatherGroup(weather->State()));
}
