#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
void LoadMotionSlot(s32, s32);
void LoadWildAnimalModel(s32);
void UnsetGameTime(GameTime*);

void LoadWildlifeResources() {
    s32 resources[] = {0x43, 0x48, 0x44, 0x45, 0x46};
#ifdef AWL_HOST
    s32 actor = gRuntimeState->field3F8;
#else
    s32 actor = Field<s32>(gRuntimeState, 0x3F8);
#endif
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

#include "game/WildlifeTask.h"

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
            SetActive(true);
        }
    } else if (weather->State() != 5) {
        delay.Reset();
        SetActive(true);
    } else if (delay.deadline <= *gClock) {
        SetActive(false);
    }
    return 0;
}
