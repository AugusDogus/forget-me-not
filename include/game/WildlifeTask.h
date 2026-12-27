#ifndef GAME_WILDLIFE_TASK_H
#define GAME_WILDLIFE_TASK_H

#include "game/GameTime.h"
#include "game/Task.h"

extern "C" void UnsetGameTime(GameTime*);

#ifdef AWL_HOST
namespace Wildlife {
struct Actor;
}
#else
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

#endif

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

#ifdef AWL_HOST
    Task* CreateActor(s32 species, s32 id);
    void SetActive(bool value);
    Wildlife::Actor* actor;
#else
    void SetActive(bool value) { actor->SetActive(value); }
    WildlifeVisibility* actor;
#endif
    WeatherDelay delay;
};

#endif
