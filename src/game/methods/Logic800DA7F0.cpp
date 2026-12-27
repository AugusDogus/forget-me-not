#include "dolphin/mtx.h"
#include "game/DayTimer.h"
#include "game/WeatherParticles.h"
#include "game/Random.h"

struct PreloadGroups;
struct PreloadRecord;

extern "C" {
// The lower bounds are initialized in writable small data with the upper bounds.
#ifdef __MWERKS__
#pragma push
#pragma explicit_zero_data on
#endif
s32 firstCloudTexture = 0;
s32 lastCloudTexture = 2;
s32 minimumCloudOpacity = 0;
s32 maximumCloudOpacity = 255;
#ifdef __MWERKS__
#pragma pop
#endif

extern PreloadGroups* gPreloadManager;
void OSReport(const char*, ...);
PreloadRecord* GetPreloadedTexture(PreloadGroups*, s32, s32);
u8 WrapWeatherCoordinate(f32*, f32, f32);
f32 GetDayTimerProgress(DayTimer*, s32, s32);
s32 RandomizeDayTimerStart(DayTimer*, s32, f32);

static inline f32 CloudCoordinate() {
    s32 coordinate = static_cast<s32>(NextRandom() % 4800001) - 2400000;
    return coordinate / 1000.0f;
}

static inline void RandomizeCloud(Particle* cloud) {
    cloud->position.x = CloudCoordinate();
    cloud->position.y = 500.0f;
    cloud->position.z = CloudCoordinate();
    s32 first = firstCloudTexture;
    cloud->texture = first + NextRandom() % (lastCloudTexture - first + 1);
    GetPreloadedTexture(gPreloadManager, 3, cloud->texture);
    s32 minimum = minimumCloudOpacity;
    cloud->opacity = minimum + NextRandom() % (maximumCloudOpacity - minimum + 1);
}

bool UpdateCloudParticle(CloudTask* self, Particle* cloud) {
    bool expired = false;
    cloud->position.x += self->wind.x;
    cloud->position.z += self->wind.z;
    if (WrapWeatherCoordinate(&cloud->position.x, -2400.0f, 2400.0f)) {
        f32 x = cloud->position.x;
        RandomizeCloud(cloud);
        cloud->position.x = x;
    }
    if (WrapWeatherCoordinate(&cloud->position.z, -2400.0f, 2400.0f)) {
        f32 z = cloud->position.z;
        RandomizeCloud(cloud);
        cloud->position.z = z;
    }
    switch (cloud->phase) {
    case Particle::Steady:
        break;
    case Particle::FadeIn:
        if (GetDayTimerProgress(gDayTimer, cloud->start, self->settings.duration) >= 1.0f) {
            cloud->phase = Particle::Steady;
        }
        break;
    case Particle::FadeOut:
        if (GetDayTimerProgress(gDayTimer, cloud->start, self->settings.duration) >= 1.0f) {
            expired = true;
        }
        break;
    }
    return expired;
}
}

void CloudTask::Create(u8 phase, f32 offset) {
    Node* node = cloudPool.Take();
    if (!node) {
        OSReport("failed to allocate cloud node.\n");
        return;
    }
    active.Append(node);
    Particle* cloud = node->value;
    RandomizeCloud(cloud);
    cloud->start = RandomizeDayTimerStart(gDayTimer, settings.duration, offset);
    cloud->phase = phase;
}

void CloudTask::Release(Node* node) {
    node->Detach();
    cloudPool.freeList.Append(node);
}
