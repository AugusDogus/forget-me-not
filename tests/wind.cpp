#include <cassert>
#include <cmath>
#include <cstring>

#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Wind.h"
#include "save_stream.h"

GameClock* gClock;
Wind::Manager* gWind;

// The empty destructor shares a translation unit with static rendering effects.
Wind::Manager::~Manager() {}

struct WindSway {
    s32 mode;
};

extern "C" {
WindSway plantWindSway = {-1}, grassWindSway = {-1};

WindSway* SetWindSwayMode(WindSway* sway, s32 mode) {
    sway->mode = mode;
    return sway;
}
}

int main() {
    GameClock clock;
    DayTimer timer;
    gDayTimer = &timer;
    clock.Set(0, 0, 0, 0, 13, 30, 0);

    SaveBuffer<44> stream;
    {
        Wind::Manager wind;
        assert(Wind::Manager::Instance() == &wind);
        assert(plantWindSway.mode == 0 && grassWindSway.mode == 1);
        wind.SetSpeed(1);
        wind.SetDirection(0);
        assert(wind.speed.current == 1 && wind.speed.target == 1 && wind.speed.interval == 27);
        assert(wind.direction.current == 0 && wind.direction.target == 0 && wind.direction.interval == 4);

        wind.speed.target = 2;
        wind.speed.begin = 48600;
        wind.speed.end = 50400;
        wind.direction.target = 7;
        wind.direction.turn = -1;
        wind.direction.begin = 43200;
        wind.direction.end = 44100;
        Wind::Manager::Instance()->Transfer(&stream);
        const s32 expected[] = {1, 2, 48600, 50400, 27, 0, 7, -1, 43200, 44100, 4};
        assert(stream.calls == 11 && stream.cursor == sizeof(expected));
        assert(std::memcmp(stream.bytes, expected, sizeof(expected)) == 0);
    }
    assert(Wind::Manager::Instance() == nullptr);

    Wind::Manager restored;
    stream.Rewind();
    SaveRecord& record = restored;
    record.Transfer(&stream);
    assert(stream.calls == 11 && stream.cursor == sizeof(stream.bytes));
    assert(restored.speed.current == 1 && restored.speed.target == 2);
    assert(restored.speed.begin == 48600 && restored.speed.end == 50400 && restored.speed.interval == 27);
    assert(restored.direction.current == 0 && restored.direction.target == 7 && restored.direction.turn == -1);
    assert(restored.direction.begin == 43200 && restored.direction.end == 44100 && restored.direction.interval == 4);
    clock.Set(0, 0, 0, 0, 13, 45, 0);
    assert(GetInterpolatedWindSpeed(&restored.speed) == 1.5f);
    clock.Set(0, 0, 0, 0, 12, 7, 30);
    Vec first, last, direction;
    f32 blend;
    GetWindDirectionBlend(&restored.direction, &first, &last, &blend);
    assert(blend == 0.5f && std::fabs(first.x) < 0.00001f && first.z == -1.0f);
    assert(std::fabs(last.x + 0.707107f) < 0.00001f && std::fabs(last.z + 0.707107f) < 0.00001f);
    GetWindDirectionVector(&restored.direction, &direction);
    assert(std::fabs(direction.x + 0.382683f) < 0.00001f && std::fabs(direction.z + 0.923880f) < 0.00001f);
    clock.AddSeconds(450);
    UpdateWindDirection(&restored.direction);
    assert(restored.direction.current == 7 && restored.direction.target == 7);

    // A transition that ends at 86400 completes at midnight, before the
    // first seasonal rolls of the new day (96 for speed and 16 for direction).
    clock.Set(0, 0, 0, 0, 23, 59, 59);
    restored.speed.begin = 84600;
    restored.speed.end = 86400;
    restored.speed.interval = 47;
    restored.direction.interval = 7;
    UpdateWindSpeed(&restored.speed);
    assert(restored.speed.current == 1 && restored.speed.target == 2);
    clock.AddSeconds(1);
    UpdateWindSpeed(&restored.speed);
    UpdateWindDirection(&restored.direction);
    assert(restored.speed.current == 2 && restored.speed.target == 2 && restored.speed.interval == 0);
    assert(restored.direction.current == 7 && restored.direction.target == 0);
    assert(restored.direction.turn == 1 && restored.direction.interval == 0);
    assert(restored.direction.begin == 0 && restored.direction.end == 900);
    clock.AddMinutes(15);
    UpdateWindDirection(&restored.direction);
    assert(restored.direction.current == 0);
    gDayTimer = nullptr;
}
