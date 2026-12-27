#include "game/CameraFrustum.h"
#include "game/Memory.h"
#include "game/WeatherParticles.h"
#include "game/DayTimer.h"

#ifndef AWL_HOST
struct SnowDrawer : DrawTask, ParticleList {
    SnowDrawer(ObjectDrop*);
    virtual ~SnowDrawer();
    virtual s32 Draw(u32);
    virtual void Configure(const WeatherSettings*);
    virtual void Create(u8 phase, f32 offset);
    virtual void Release(Node*);
    void Update();

    WeatherSettings settings;
    bool enabled;
    Vec direction;
    ObjectDrop* parent;
};
#endif

static CameraFrustum dropFrustum;

extern "C" {
u8* dropDisplayList;
u32 dropDisplayListSize;
u8 dropDisplayListUsed;
}

ObjectDrop::ObjectDrop() {
    BuildCameraFrustum(&dropFrustum, 30.0f, 1.3333334f, 1.0f, 30.0f);
    dropPool.Allocate(1000);
    dropDisplayListSize = 0x8140;
    dropDisplayList = new ("ObjectDrop.cpp", 60) u8[dropDisplayListSize];
    dropDisplayListUsed = 0;
    refresh = true;
    rain = new ("ObjectDrop.cpp", 65) RainTask(this);
    snow = new ("ObjectDrop.cpp", 66) SnowDrawer(this);
}

ObjectDrop::~ObjectDrop() {
    delete snow;
    delete rain;
    dropPool.Clear();
    delete[] dropDisplayList;
}

extern "C" void GetDayTimerWeatherSettings(DayTimer*, WeatherSettings*);

s32 ObjectDrop::BeginUpdate(u32) {
    gTasks->UpdateQueue::Register(this, 0x1000);
    return 0;
}

s32 ObjectDrop::LateUpdate(u32) {
    WeatherSettings settings;
    GetDayTimerWeatherSettings(gDayTimer, &settings);
    if (settings.start == 4) {
        if (settings.end == 3 || settings.end == 5) {
            if (settings.offset < 0.5f) {
                settings.end = 2;
                settings.offset *= 2.0f;
                settings.duration /= 2;
            } else {
                settings.start = 2;
                settings.offset = 2.0f * (settings.offset - 0.5f);
                settings.duration /= 2;
            }
        }
    } else if (settings.start == 3 || settings.start == 5) {
        if (settings.end == 4) {
            if (settings.offset < 0.5f) {
                settings.end = 2;
                settings.offset *= 2.0f;
            } else {
                settings.start = 2;
                settings.offset = 2.0f * (settings.offset - 0.5f);
            }
        }
    }

    GetCameraFrustumWorldBounds(&dropFrustum, &min, &max);
    WeatherSettings& previous = this->settings;
    if (refresh || previous.start != settings.start || previous.end != settings.end) {
        refresh = false;
        previous = settings;
        rain->FinishTransition();
        snow->FinishTransition();
        rain->Configure(&settings);
        snow->Configure(&settings);
    }
    previous = settings;
    rain->Update();
    snow->Update();
    dropDisplayListUsed = 0;
    return 0;
}

s32 ObjectDrop::Draw(u32) {
    return 0;
}
