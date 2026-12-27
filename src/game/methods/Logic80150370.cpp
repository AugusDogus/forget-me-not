#include "game/DayTimer.h"
#include "game/MapResources.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
typedef MapSoundListener ListenerAreas;
typedef MapSound TrackRegion;
#else
struct ListenerAreas {
    u8 fields[0x50];
    AreaResult levels[16];
};

struct TrackRegion {
    u8 fields[0x34];
    s32 kind;
    SoundRegion region;
};
#endif

struct WeatherSettings {
    u32 start, end;
    f32 offset;
    s32 duration;
};

extern "C" {
void GetDayTimerWeatherSettings(DayTimer*, WeatherSettings*);

void ResolveMapSoundArea(ListenerAreas* self, AreaResult* result, const TrackRegion* track, Vec* listener) {
    result->zone = AreaResult::Outside;
    result->weight = 0.0f;
#ifdef AWL_HOST
    switch (track->category) {
#else
    switch (track->kind) {
#endif
    case 0x20000:
        result->zone = AreaResult::Inside;
        result->weight = 1.0f;
        break;
    case 0x10000:
        if (self->levels[6].zone == AreaResult::Outside) {
            result->zone = AreaResult::Inside;
            result->weight = 1.0f;
        }
        break;
    case 0x10001:
        if (self->levels[5].zone == AreaResult::Outside) {
            result->zone = self->levels[2].zone;
            result->weight = self->levels[2].weight;
        }
        break;
    case 0x10002:
        switch (self->levels[2].zone) {
        case AreaResult::Outside:
            result->zone = self->levels[5].zone;
            result->weight = self->levels[5].weight;
            break;
        case AreaResult::Near:
            switch (self->levels[5].zone) {
            case AreaResult::Outside:
                result->zone = self->levels[2].zone;
                result->weight = self->levels[2].weight;
                break;
            case AreaResult::Near:
            case AreaResult::Inside:
                result->zone = self->levels[5].zone;
                result->weight = self->levels[5].weight;
                break;
            }
            break;
        case AreaResult::Inside:
            switch (self->levels[5].zone) {
            case AreaResult::Outside:
            case AreaResult::Near:
                result->zone = self->levels[2].zone;
                result->weight = self->levels[2].weight;
                break;
            case AreaResult::Inside:
                result->zone = AreaResult::Inside;
                result->weight = self->levels[2].weight + self->levels[5].weight;
                if (result->weight < 0.0f)
                    result->weight = 0.0f;
                if (result->weight > 1.0f)
                    result->weight = 1.0f;
                break;
            }
            break;
        }
        break;
    case 0x10003: {
        SoundRegion region;
#ifdef AWL_HOST
        CopyVector(&region.center, &track->position);
        region.radius = track->radius;
#else
        CopyVector(&region.center, &track->region.center);
        region.radius = track->region.radius;
#endif
        gMapWorld->Measure(result, &region, 0, NULL, listener, 0.0f);
        break;
    }
    case 0x10004: {
        WeatherSettings weather;
        GetDayTimerWeatherSettings(gDayTimer, &weather);
        if (weather.start == 3 && weather.end == 3) {
            result->weight = 1.0f;
        } else if (weather.start == 3) {
            if (weather.end == 5) {
                result->weight = 1.0f;
            } else {
                result->weight = 1.0f - weather.offset;
            }
        } else if (weather.end == 3) {
            result->weight = weather.offset;
        } else {
            result->weight = 0.0f;
        }
        if (result->weight > 0.0f) {
            result->zone = AreaResult::Inside;
        } else {
            result->zone = AreaResult::Outside;
        }
        break;
    }
    case 0x10005: {
        WeatherSettings weather;
        GetDayTimerWeatherSettings(gDayTimer, &weather);
        if (weather.start == 5 && weather.end == 5) {
            result->weight = 1.0f;
        } else if (weather.start == 5) {
            result->weight = 1.0f - weather.offset;
        } else if (weather.end == 5) {
            result->weight = weather.offset;
        } else {
            result->weight = 0.0f;
        }
        if (result->weight > 0.0f) {
            result->zone = AreaResult::Inside;
        } else {
            result->zone = AreaResult::Outside;
        }
        break;
    }
    default:
#ifdef AWL_HOST
        const AreaResult& level = self->levels[track->category];
#else
        const AreaResult& level = self->levels[track->kind];
#endif
        result->zone = level.zone;
        result->weight = level.weight;
        break;
    }
}
}
