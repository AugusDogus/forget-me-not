#ifndef GAME_WEATHER_H
#define GAME_WEATHER_H

#include "game/SaveRecord.h"
#include "game/Singleton.h"
#include "game/Timestamp.h"

struct Weather;
extern Weather* gWeather;

struct Weather : SaveRecord, Singleton<Weather, &gWeather> {
    enum { NoForecast = 19 };

    Timestamp firstChangeTime, secondChangeTime, transitionEnd;
    s32 forecast, state, previous;
    bool firstViewed, secondViewed;
    s32 firstForecast, secondForecast;

    Weather();
    virtual ~Weather();
    virtual void Transfer(void*);
    int State() const;
};

struct WeatherChoice {
    u8 forecast;
    u8 chance;
};

extern "C" {
void UpdateWeather(Weather*, u32 events);
void GetWeatherTransition(Weather*, s32* from, s32* to, f32* progress);
void SetWeatherImmediately(Weather*, s32 state);
s32 GetRegionalWeatherForecast(const Weather*, s32 region);
Weather* MarkWeatherForecastViewed(Weather*, s32 region);
void ScheduleWeatherChanges(Weather*, s32 phase);
void ScheduleWeatherChangeTimes(Weather*, s32 phase);
void InitializeRegionalForecasts(Weather*);
s32 ChooseWeatherForecast(Weather*, s32 phase);
const WeatherChoice* GetSeasonalWeatherChoices(Weather*);
s32 RollWeatherChoice(const WeatherChoice*, s32 forecast, u8 penalty);
s32 GetFirstForecastState(const Weather*, u32 forecast);
s32 GetSecondForecastState(const Weather*, u32 forecast);
}

#endif
