#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"
#include "game/DayTimer.h"
#include "game/WeatherParticles.h"
#include "game/Random.h"

extern "C" {
f32 GetDayTimerProgress(DayTimer*, s32, s32);

void DrawRainParticle(RainTask* self, const Particle* drop) {
    ObjectDrop* rain = self->parent;
    f32 t = GetDayTimerProgress(gDayTimer, drop->start, rain->settings.duration);
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    f32 opacity;
    switch (static_cast<u8>(drop->phase)) {
    case Particle::FadeIn:
        opacity = t;
        break;
    case Particle::FadeOut:
        opacity = 1.0f - t;
        break;
    case Particle::Steady:
        opacity = 1.0f;
        break;
    }

    GXBegin(GX_LINES, GX_VTXFMT0, 2);
    GXPosition3f32(drop->position.x, drop->position.y, drop->position.z);
    int intensity = static_cast<u8>(32.0f * opacity);
    GXWGFifo.u8 = intensity;
    GXWGFifo.u8 = intensity;
    GXWGFifo.u8 = intensity;

    GXPosition3f32(drop->position.x, 4.5f + drop->position.y, drop->position.z);
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 0;
}
}

static inline f32 RandomPosition(f32 min, f32 max, f32 factor) {
    s32 low;
    s32 high = static_cast<s32>(max * factor);
    low = static_cast<s32>(min * factor);
    return static_cast<s32>(low + NextRandom() % (high - low + 1)) / factor;
}

extern "C" {
ParticlePool* GetDropParticlePool(ObjectDrop*);
s32 RandomizeDayTimerStart(DayTimer*, s32, f32);
void OSReport(const char*, ...);
}

void RainTask::Create(u8 phase, f32 offset) {
    Node* node = GetDropParticlePool(parent)->Take();
    if (!node) {
        OSReport("failed to allocate rain node.\n");
        return;
    }

    active.Append(node);
    ObjectDrop* rain = parent;
    Particle* drop = node->value;
    Vec& min = rain->min;
    Vec& max = rain->max;
    drop->position.x = RandomPosition(min.x, max.x, 1000.0f);
    drop->position.y = RandomPosition(min.y, max.y, 1000.0f);
    drop->position.z = RandomPosition(min.z, max.z, 1000.0f);
    drop->start = RandomizeDayTimerStart(gDayTimer, parent->settings.duration, offset);
    drop->phase = phase;
}

void RainTask::Release(Node* node) {
    ParticlePool* pool = GetDropParticlePool(parent);
    node->Detach();
    pool->freeList.Append(node);
}
