#ifndef GAME_FRAME_EVENTS_H
#define GAME_FRAME_EVENTS_H

#include "game/GameTime.h"
#include "game/Singleton.h"

struct GameClock;
extern GameClock* gClock;

struct GameClock : GameTime, Singleton<GameClock, &gClock> {
    GameClock() : Singleton<GameClock, &gClock>(this), running(false), flag09(true), suspended(true), flag0B(false), flag0C(false) {}

    bool running;
    bool flag09;
    bool suspended;
    bool flag0B;
    bool flag0C;
};

struct Weather;
extern Weather* gWeather;

extern const u32 TickEvent;
extern const u32 PausedEvent;
extern const u32 MinuteEvent;
extern const u32 TenMinuteEvent;
extern const u32 HourEvent;
extern const u32 MidnightEvent;
extern const u32 NoonEvent;
extern const u32 Weather35Event;
extern const u32 Weather4Event;
extern const u32 ScenePairEvent;
extern const u32 SceneChangeEvent;

u32 GetFrameEvents();
void SignalScenePair();
void SignalSceneChange();

#endif
