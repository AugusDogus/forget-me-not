#include <cassert>
#include <cstring>

#include "dolphin/gx/GXStruct.h"
#include "game/GameTime.h"
#include "game/Random.h"

#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Scene.h"
#include "hsd/Controller.h"
#include "save_stream.h"

static_assert(sizeof(u32) == 4, "GameCube counters must be 32 bits");

static void calendar() {
    const int chapter[] = { 0, 1, 1, 2, 2, 2, 3, 3, 4, 5 };
    const int inChapter[] = { 0, 0, 1, 0, 1, 2, 0, 1, 0, 0 };
    const int phases[] = {
        7, 7, 0, 0, 0, 0, 0, 0, 1, 1,
        1, 1, 2, 2, 2, 2, 2, 2, 3, 3,
        3, 3, 4, 4, 4, 4, 4, 4, 5, 5,
        5, 5, 6, 6, 6, 6, 6, 6, 7, 7,
    };
    GameTime time;
    for (u32 day = 0; day < 400; ++day) {
        const u32 year = day / 40;
        const u32 season = day / 10 % 4;
        const u32 ch = chapter[year];
        const u32 y = inChapter[year];
        assert(!time.PastLastChapter());
        assert(time.Chapter() == ch && time.YearInChapter() == y);
        assert(time.Year() == year && time.Season() == season);
        assert(time.Day() == day % 10 && time.TotalDays() == day);
        assert(time.HalfSeason() == day / 5 % 8);
        assert(time.SeasonPhase() == phases[day % 40]);
        GameTime end;
        end.Set(ch, y, season, day % 10, 23, 59, 59);
        assert(end.Hour() == 23 && end.Minute() == 59 && end.Second() == 59);
        assert(end.TotalMinutes() == (day + 1) * 1440 - 1);
        assert((end - time).ticks == 863990);
        assert(end > time && end >= time && time < end && time <= end);
        assert(!time.RoundUpMinute());
        assert(end.RoundUpMinute());
        time.AddDays(1);
        assert(end.ticks == time.ticks);
        assert(end >= time && end <= time && !(end < time) && !(end > time));
    }
    assert(time.PastLastChapter() && time.Chapter() == 5);
    assert(time.YearInChapter() == 0);
    time.AddYears(2);
    assert(time.Year() == 12 && time.YearInChapter() == 2 && time.Chapter() == 5);
}

static void arithmetic() {
    GameTime time;
    time.AddHours(24);
    time.AddMinutes(61);
    time.AddSeconds(62);
    assert(time.Day() == 1 && time.Hour() == 1 && time.Minute() == 2 && time.Second() == 2);
    for (u32 ticks = 0; ticks < 600; ++ticks) {
        time.ticks = ticks;
        // Only whole seconds affect rounding. The subsecond digit survives.
        assert(time.RoundUpMinute() == (ticks >= 10));
        assert(time.ticks == (ticks < 10 ? ticks : 600 + ticks % 10));
    }
    time.ticks = 0xFFFFFFFF;
    time.AddSeconds(1);
    assert(time.ticks == 9);
    GameTime zero;
    assert((zero - time).ticks == 0xFFFFFFF7);
}

static void randomChoices() {
    assert(NextRandom() == 0xD3DC0000);
    assert(NextRandom() == 0xD665A704);
    const u8 weights[] = { 0, 19, 0, 50, 31 };
    assert(ChooseWeighted(weights, 5) == 1); // roll 19
    assert(ChooseWeighted(weights, 5) == 4); // roll 70
    assert(ChooseWeighted(weights, 5) == 3); // roll 51
    assert(ChooseWeighted(weights, 0) == 0);
    assert(ChooseWeighted(weights, 2) == 1); // roll 16
    assert(ChooseWeighted(weights, 2) == 0); // roll 88 exceeds the sum
}

GameClock* gClock;
Weather* gWeather;
PadLibData HSD_PadLibData;
static u32 frame;

u32 GetFrameCount() {
    return frame;
}

static int weatherWarnings;
struct ScreenFade;
extern "C" {
ScreenFade* gScreenEffectsAlias;
void StartScreenFadeToColor(ScreenFade*, GXColor color, f32 duration, bool hold, bool overlay) {
    assert(color.r == 255 && color.g == 0 && color.b == 0 && color.a == 128);
    // Compare the stored floats even when x87 evaluates literals at higher precision.
    const f32 expected = 0.2f;
    assert(std::memcmp(&duration, &expected, sizeof(expected)) == 0 && hold && !overlay);
    ++weatherWarnings;
}
}

static void events() {
    GameClock clock = {};
    Weather weather;
    assert(gWeather == &weather && weather.State() == 0 && weather.previous == 0);
    assert(weather.firstChangeTime.ticks == 0xffffffff && weather.secondChangeTime.ticks == 0xffffffff);
    assert(weather.transitionEnd.ticks == 0xffffffff && weather.forecast == 0);
    assert(!weather.firstViewed && !weather.secondViewed);
    assert(weather.firstForecast == Weather::NoForecast && weather.secondForecast == Weather::NoForecast);
    assert(gClock == &clock && clock.suspended && clock.flag09);
    assert(GetFrameEvents() == 0x800);
    clock.suspended = false;

    assert(GetFrameEvents() == 0x801);
    clock.running = true;
    assert(GetFrameEvents() == 0x1F); // midnight and the six-frame tick
    frame = 1;
    clock.AddHours(12);
    assert(GetFrameEvents() == 0x2E);
    clock.AddMinutes(10);
    assert(GetFrameEvents() == 6);
    clock.AddMinutes(1);
    assert(GetFrameEvents() == 4);
    clock.AddSeconds(1);
    assert(GetFrameEvents() == 0);
    frame = 6;
    weather.state = 3;
    assert(GetFrameEvents() == 0x41);
    weather.state = 4;
    assert(GetFrameEvents() == 0x81);
    weather.state = 5;
    SignalSceneChange();
    SignalScenePair();
    assert(GetFrameEvents() == 0x2141);
    assert(GetFrameEvents() == 0x41);
    clock.suspended = true;
    SignalSceneChange();
    assert(GetFrameEvents() == 0x800);
    clock.suspended = false;
    assert(GetFrameEvents() == 0x41);
}

static void weatherChanges() {
    GameClock clock;
    Weather weather;
    clock.AddDays(2);
    Timestamp yesterday;
    yesterday.AddHours(47);
    assert(yesterday.DaysSince(nullptr) == 1 && yesterday.DaysSince(&yesterday) == 0);
    UpdateWeather(&weather, MidnightEvent);
    assert(weather.firstChangeTime.Hour() <= 4 && weather.firstChangeTime.Day() == 2);
    assert(weather.secondChangeTime.Hour() >= 6 && weather.secondChangeTime.Hour() <= 10);
    assert(GetRegionalWeatherForecast(&weather, 0) == 1 && GetRegionalWeatherForecast(&weather, 1) == 6);
    MarkWeatherForecastViewed(&weather, 1);
    assert(!weather.firstViewed && weather.secondViewed);

    // Forecast 12 changes to state 3, then 2. Each change starts after its scheduled tick.
    weather.forecast = 12;
    clock.ticks = weather.firstChangeTime.ticks;
    UpdateWeather(&weather, 0);
    assert(weather.State() == 0);
    clock.AddMinutes(30);
    UpdateWeather(&weather, 0);
    s32 from, to;
    f32 progress;
    GetWeatherTransition(&weather, &from, &to, &progress);
    assert(from == 0 && to == 3 && progress == 0.5f);
    assert(weather.firstChangeTime.ticks == 0xffffffff);
    clock.AddMinutes(30);
    GetWeatherTransition(&weather, &from, &to, &progress);
    assert(from == 0 && to == 3 && progress == 1.0f);
    ++clock.ticks;
    GetWeatherTransition(&weather, &from, &to, &progress);
    assert(from == 3 && to == 3 && progress == 0.0f);
    clock.ticks = weather.secondChangeTime.ticks + 1;
    UpdateWeather(&weather, 0);
    assert(weather.previous == 3 && weather.State() == 2);
    assert(weather.secondChangeTime.ticks == 0xffffffff);

    SetWeatherImmediately(&weather, 4);
    assert(weather.previous == 4 && weather.State() == 4 && weather.transitionEnd.ticks == 0xffffffff);
    clock.Set(0, 0, 1, 2, 12, 0, 0);
    UpdateWeather(&weather, NoonEvent);
    assert(weather.forecast == 4 && weather.firstForecast == 4 && weather.secondForecast == 0);
    assert(!weather.firstViewed && !weather.secondViewed);
}

static void weatherSave() {
    Weather weather;
    weather.firstChangeTime.ticks = 1200;
    weather.secondChangeTime.ticks = 4800;
    weather.transitionEnd.ticks = 900;
    weather.forecast = 12;
    weather.state = 3;
    weather.previous = 2;
    weather.firstViewed = true;
    weather.firstForecast = 9;
    weather.secondForecast = 1;

    SaveBuffer<34> stream;
    SaveRecord& record = weather;
    record.Transfer(&stream);
    assert(stream.cursor == sizeof(stream.bytes) && stream.calls == 10);
    assert(stream.bytes[24] == 1 && stream.bytes[25] == 0);
    SetWeatherImmediately(&weather, 5);
    weather.forecast = 0;
    weather.firstViewed = false;
    weather.secondViewed = true;
    weather.firstForecast = weather.secondForecast = Weather::NoForecast;
    stream.Rewind();
    record.Transfer(&stream);
    assert(weather.firstChangeTime.ticks == 1200 && weather.secondChangeTime.ticks == 4800);
    assert(weather.transitionEnd.ticks == 900 && weather.State() == 3 && weather.previous == 2);
    assert(weather.forecast == 12 && weather.firstViewed && !weather.secondViewed);
    assert(weather.firstForecast == 9 && weather.secondForecast == 1);
    assert(weatherWarnings == 0);

    s32 invalid = 6;
    std::memcpy(stream.bytes + 16, &invalid, sizeof(invalid));
    stream.Rewind();
    record.Transfer(&stream);
    assert(weatherWarnings == 1 && weather.State() == 0 && weather.previous == 2);
}

static void timing() {
    assert(SceneInterval(0) == 2 && SceneInterval(16) == 2);
    assert(SceneInterval(17) == 1 && SceneInterval(41) == 1);
    assert(SceneInterval(42) == 2 && SceneInterval(43) == 1);
    assert(SceneInterval(46) == 1 && SceneInterval(47) == 2 && SceneInterval(48) == 2);
    SetPadRepeat(1);
    assert(HSD_PadLibData.repeatStart == 30 && HSD_PadLibData.repeatInterval == 6);
    SetPadRepeat(2);
    assert(HSD_PadLibData.repeatStart == 15 && HSD_PadLibData.repeatInterval == 3);
    SetPadRepeat(32);
    assert(HSD_PadLibData.repeatStart == 1 && HSD_PadLibData.repeatInterval == 1);
    for (int scene = -1; scene <= 49; ++scene) {
        assert(IsPairedScene(scene) == (scene == 4 || scene == 6 || scene == 14));
        assert(IsMinigameScene(scene) == (scene >= 7 && scene <= 9));
        assert(IsConsoleScene(scene) == ((scene >= 0 && scene <= 2) || scene == 15 ||
               (scene >= 17 && scene <= 28) || (scene >= 31 && scene <= 41) ||
               scene == 44 || scene == 45));
    }
}

int main() {
    events();
    assert(gClock == nullptr && gWeather == nullptr);
    timing();
    calendar();
    arithmetic();
    randomChoices();
    weatherChanges();
    weatherSave();
}
