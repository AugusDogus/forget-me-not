#include "dolphin/types.h"
#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#endif

static inline bool IsItemGroup(s32 id) {
    if (static_cast<u32>(id - 7) <= 14 || id == 22) {
        return true;
    }
    return false;
}

extern "C" s32 GetMilkQualityIndex(s32 id) {
    if (!IsItemGroup(id)) {
        return 0;
    }
    s32 index = 0;
    switch (id) {
    case 7:
    case 11:
    case 15:
    case 19:
        index = 0;
        break;
    case 8:
    case 12:
    case 16:
    case 20:
        index = 1;
        break;
    case 9:
    case 13:
    case 17:
    case 21:
        index = 2;
        break;
    case 10:
    case 14:
    case 18:
    case 22:
        index = 3;
        break;
    }
    return index;
}

struct SceneState {
    s32 id;
    u32 state;
    void (SceneState::*callback)();

    SceneState(s32 id);
    virtual ~SceneState();
    virtual s32 Update();
    virtual void Draw();
    virtual void Reset();
    void Idle();
};

SceneState::SceneState(s32 id) : id(-1), state(0), callback(&SceneState::Idle) {
    this->id = id;
}

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern void* gFileUpdater;
extern SceneController* gSceneController;
void AdvanceGameClock(GameClock*);
void UpdateWeather(Weather*, u32);
void SelectFileUpdate(void*, s32);

#ifdef AWL_HOST
void UpdateSceneClockAndWeather(Scene* self, u32 events) {
    GameClock* clock = gClock;
    clock->flag09 = !gRuntimeState->field3F0;
#else
void UpdateSceneClockAndWeather(void* self, u32 events) {
    GameClock* clock = gClock;
    if (Field<bool>(gRuntimeState, 0x3F0)) {
        clock->flag09 = false;
    } else {
        clock->flag09 = true;
    }
#endif
    AdvanceGameClock(clock);
    UpdateWeather(gWeather, events);
    ScreenFade& fade = gScreenEffects->fade;
#ifdef AWL_HOST
    switch (self->state) {
#else
    switch (Field<s32>(self, 4)) {
#endif
    case 0:
        if (clock->flag0B) {
            clock->AddSeconds(-2);
            clock->running = false;
#ifdef AWL_HOST
            self->state = 1;
#else
            Field<s32>(self, 4) = 1;
#endif
            GXColor clear = {0, 0, 0, 0};
            GXColor black = {0, 0, 0, 255};
            fade.Start(clear, black, 1.0f, true, false);
        }
        break;
    case 1:
        if (!fade.IsFading()) {
            clock->running = false;
            SelectFileUpdate(gFileUpdater, 1);
            gSceneController->Request(39, false);
        }
        break;
    }
}
}
