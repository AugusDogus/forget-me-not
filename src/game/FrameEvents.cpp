#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Frame.h"

static bool scenePair;
static bool sceneChange;

u32 GetFrameEvents() {
    GameClock* clock = gClock;
    u32 events = 0;
    if (GetFrameCount() % 6 == 0) {
        events |= TickEvent;
    }

    if (!clock->running) {
        events |= PausedEvent;
    } else if (clock->Second() == 0) {
        events |= MinuteEvent;
        if (clock->Minute() % 10 == 0) {
            events |= TenMinuteEvent;
        }
        if (clock->Minute() == 0) {
            events |= HourEvent;
            if (clock->Hour() == 0) {
                events |= MidnightEvent;
            }
            if (clock->Hour() == 12) {
                events |= NoonEvent;
            }
        }
    }

    int state = gWeather->State();
    if (state == 3 || state == 5) {
        events |= Weather35Event;
    } else if (state == 4) {
        events |= Weather4Event;
    }
    if (scenePair) {
        events |= ScenePairEvent;
        scenePair = false;
    }
    if (sceneChange) {
        events |= SceneChangeEvent;
        sceneChange = false;
    }
    if (clock->suspended) {
        events = 0x800;
    }
    return events;
}

void SignalScenePair() {
    scenePair = true;
}

void SignalSceneChange() {
    sceneChange = true;
}
