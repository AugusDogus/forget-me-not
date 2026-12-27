#include "game/Weather.h"

extern "C" void InitializeRegionalForecasts(Weather* self) {
    if (self->firstForecast == Weather::NoForecast && self->secondForecast == Weather::NoForecast) {
        const WeatherChoice* choices = GetSeasonalWeatherChoices(self);
        self->firstForecast = choices[0].forecast;
        self->secondForecast = choices[1].forecast;
        self->firstViewed = false;
        self->secondViewed = false;
    }
}
