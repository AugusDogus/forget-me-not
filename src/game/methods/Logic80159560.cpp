#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Task.h"

extern "C" {
extern void* gRuntimeState;
void LoadMotionSlot(s32, s32);
void LoadWildAnimalModel(s32);
void UnsetGameTime(GameTime*);

void LoadWildlifeResources() {
    s32 resources[] = {0x43, 0x48, 0x44, 0x45, 0x46};
    s32 actor = Field<s32>(gRuntimeState, 0x3F8);
    s32 index = actor - 0x2C;
    LoadMotionSlot(resources[index], 0);
    LoadWildAnimalModel(actor);
}

s32 GetWildlifeActorId(s32 actor) {
    switch (actor) {
    case 0x2C:
        return 0x3D;
    case 0x30:
        return 0x40;
    case 0x2F:
        return 0x3F;
    case 0x2E:
        return 0x3E;
    case 0x2D:
        return 0x41;
    default:
        return actor;
    }
}
}

struct WildlifeVisibility {
    u8 data[0xBC];
    bool active;
    u8 fieldBD[3];
    bool visible;
    u8 fieldC1[0x140 - 0xC1];
    bool enabled;

    void SetActive(bool value) {
        if (!visible) {
            active = value;
            enabled = value;
        }
    }
};

struct WeatherDelay {
    bool waiting;
    GameTime deadline;

    void Reset() {
        waiting = false;
        UnsetGameTime(&deadline);
    }
};

struct WildlifeTask : Task {
    WildlifeTask();
    virtual ~WildlifeTask();
    s32 BeginUpdate(u32 events);
    s32 EndUpdate(u32 events);
    s32 Tick(u32 events);

    WildlifeVisibility* actor;
    WeatherDelay delay;
};

WildlifeTask::WildlifeTask() {
    actor = NULL;
    delay.Reset();
}

WildlifeTask::~WildlifeTask() {}

s32 WildlifeTask::BeginUpdate(u32) {
    Weather* weather = gWeather;
    if (!delay.waiting) {
        if (weather->State() == 5) {
            delay.waiting = true;
            delay.deadline = *gClock;
            delay.deadline.AddMinutes(10);
        } else {
            delay.Reset();
            actor->SetActive(true);
        }
    } else if (weather->State() != 5) {
        delay.Reset();
        actor->SetActive(true);
    } else if (delay.deadline <= *gClock) {
        actor->SetActive(false);
    }
    return 0;
}
