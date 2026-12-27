#include "game/FrameEvents.h"
#include "game/Weather.h"

extern "C" {
void UnsetGameTime(GameTime*);

void UpdateWeather(Weather* self, u32 events) {
    enum { Midnight = 0x10, Noon = 0x20 };
    if (events & Noon) {
        ScheduleWeatherChanges(gWeather, 5);
        InitializeRegionalForecasts(self);
    } else if (events & Midnight) {
        ScheduleWeatherChanges(gWeather, 4);
        InitializeRegionalForecasts(self);
    }
    GameTime* now = gClock;
    if (self->firstChangeTime < *now) {
        self->transitionEnd.ticks = self->firstChangeTime.ticks;
        self->transitionEnd.AddMinutes(60);
        UnsetGameTime(&self->firstChangeTime);
        self->previous = self->state;
        self->state = GetFirstForecastState(self, self->forecast);
        return;
    }
    if (self->secondChangeTime < *now) {
        self->transitionEnd.ticks = self->secondChangeTime.ticks;
        self->transitionEnd.AddMinutes(60);
        UnsetGameTime(&self->secondChangeTime);
        self->previous = self->state;
        self->state = GetSecondForecastState(self, self->forecast);
    }
}
}
