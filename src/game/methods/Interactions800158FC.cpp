#include "game/Random.h"
#include "game/Weather.h"

extern s32 forecastRollMin;
extern s32 forecastRollMax;

extern "C" {
extern const u8 lbl_8023E6D4[][4];

s32 ChooseWeatherForecast(Weather* self, s32 phase) {
    if (self->firstViewed) {
        s32 minimum = forecastRollMin;
        s32 roll = minimum + NextRandom() % (forecastRollMax - minimum + 1);
        if (lbl_8023E6D4[phase][0] < roll) {
            self->forecast = self->firstForecast;
            return roll;
        }
    }
    s32 forecast = RollWeatherChoice(GetSeasonalWeatherChoices(self), Weather::NoForecast, 0);
    self->forecast = forecast;
    return forecast;
}
}
