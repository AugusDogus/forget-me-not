#include "game/Weather.h"

extern "C" void UnsetGameTime(GameTime*);

Weather::Weather()
    : Singleton<Weather, &gWeather>(this), forecast(0), state(0), previous(0), firstViewed(false),
      secondViewed(false), firstForecast(NoForecast), secondForecast(NoForecast) {
    UnsetGameTime(&firstChangeTime);
    UnsetGameTime(&secondChangeTime);
    UnsetGameTime(&transitionEnd);
}
