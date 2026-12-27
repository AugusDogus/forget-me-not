#include "dolphin/gx/GXStruct.h"
#include "game/Weather.h"

// InitializeRegionalForecasts reads the first two forecasts. On GameCube
// the second one is the zero padding after each one-choice list.
#ifdef __MWERKS__
enum { State4Count = 1 };
#else
enum { State4Count = 2 };
#endif

// The forecast checks choices in order. A chance of 255 ends the list.
extern const WeatherChoice springToSummerState4[State4Count] = {{4, 255}};
extern const WeatherChoice summerToFallState4[State4Count] = {{4, 255}};
extern const WeatherChoice summerState4[State4Count] = {{4, 255}};
extern const WeatherChoice fallState4[State4Count] = {{4, 255}};
extern const WeatherChoice winterState5[] = {{12, 95}, {17, 50}, {3, 255}};

extern const GXColor invalidWeatherFlash = {255, 0, 0, 128};
