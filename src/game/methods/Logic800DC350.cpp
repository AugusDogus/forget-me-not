#include "game/WeatherParticles.h"

extern "C" u32 GetRainParticleCount(RainTask*, s32);

void RainTask::Configure(const WeatherSettings* settings) {
    u32 start = GetRainParticleCount(this, settings->start);
    u32 end = GetRainParticleCount(this, settings->end);
    SetCounts(start, end, settings->offset, settings->duration);
}
