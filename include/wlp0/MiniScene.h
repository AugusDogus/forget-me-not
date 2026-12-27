#ifndef WLP0_MINI_SCENE_H
#define WLP0_MINI_SCENE_H

#include "game/AgcWindow.h"
#include "game/FieldView.h"
#include "sdk/world.h"
#include "wlp0/states/MiniCommon.h"

struct TimerDisplay {
    TimerDisplay(s32 format, const f32& x, const f32& y, f32 depth);
    AgcWindow frame;
    s32 mode;
    u32 minutes, seconds, tenths;
    u16 digits[7];
    u32 color;
};

struct TimerTask : MiniCommon {
    TimerTask(u32 duration, s32 format);
    virtual ~TimerTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    bool visible, countUp;
    s32 mode;
    u32 limit, limitTenths, seconds, tenths;
    f32 millis;
    u8 stopwatch[0x30];
    TimerDisplay* display;
};

struct WaitTask : MiniCommon {
    WaitTask();
    virtual ~WaitTask();
    virtual s32 BeginUpdate(u32 events);
    bool IsIdle() const { return state == 0; }

    u32 duration;
    f32 remaining;
    u8 stopwatch[0x30];
};

struct MiniTask : Task {
    MiniTask() : active(false) {}
    virtual ~MiniTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    bool active;
};

struct MinigameView : FieldView {
    explicit MinigameView(const CameraPreset& settings);
    MinigameView(Vec eye, Vec target, Vec up);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);

    CameraPreset camera;
};

extern "C" {
s32 EnterMinigameTimerState(MiniCommon*, s32);
s32 EnterMinigameWaitState(MiniCommon*, s32);
void SetMinigameTimeLimit(TimerTask*, u32);
}

#endif
