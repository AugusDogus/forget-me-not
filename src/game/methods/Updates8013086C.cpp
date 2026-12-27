#include "game/FarmOrders.h"
#include "game/Memory.h"
#include "game/DayTimer.h"
#include "game/WeatherParticles.h"

struct Weather;

extern "C" {
void GetWeatherTransition(Weather*, s32* from, s32* to, f32* blend);
extern Weather* gWeatherAlias;
void* memset(void*, int, size_t);

void GetDayTimerWeatherSettings(DayTimer*, WeatherSettings* settings) {
    s32 start;
    s32 end;
    f32 offset;

    GetWeatherTransition(gWeatherAlias, &start, &end, &offset);
    settings->start = start;
    settings->end = end;
    settings->offset = offset;
    settings->duration = 3600;
}

void ResetPendingAnimalOrder(PendingOrder* order) {
    order->kind = 0x1F;
    order->details.otherKind = 0x1F;
    memset(order->details.name, 0, sizeof(order->details.name));
    order->details.first = -1;
    order->details.second = -1;
    order->count = 0;
    order->state = 0;
}
}
