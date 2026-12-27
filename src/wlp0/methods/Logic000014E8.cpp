#include "game/State.h"
#include "game/Task.h"

// Dolphin stores the bus clock frequency in low memory.
#ifdef AWL_HOST
static const volatile u32* const busClock = &__OSBusClock;
#else
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

extern "C" void OSInitStopwatch(void*, const char*);

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"

extern "C" s32 DispatchMinigameWaitEvent(MiniCommon*, StateEvent*);
s32 WaitTask::BeginUpdate(u32) { return DispatchMinigameWaitEvent(this, NULL); }
#else
struct WaitTask : Task {
    WaitTask();
    ~WaitTask();
    s32 BeginUpdate(u32 events);
    s32 state;
    u32 duration;
    f32 remaining;
    u8 stopwatch[0x30];
};
#endif
WaitTask::WaitTask() {
    state = 0;
    duration = 0;
    remaining = 0.0f;
    OSInitStopwatch(stopwatch, "wait");
}

WaitTask::~WaitTask() {}

#ifdef AWL_HOST
s32 MiniTask::BeginUpdate(u32) {
    if (active) gTasks->DrawQueue::Register(this, 0xC011);
    return 0;
}

s32 MiniTask::Draw(u32) { return 0; }
#else
struct MiniTask : Task {
    ~MiniTask();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    bool active;
};
#endif
MiniTask::~MiniTask() {}

extern "C" {
void OSResetStopwatch(void*);
void OSStartStopwatch(void*);
void OSStopStopwatch(void*);
s64 OSCheckStopwatch(void*);
#ifdef AWL_HOST
void ResetMinigameWaitTimer(WaitTask* self) { OSResetStopwatch(self->stopwatch); }
#else
extern StateEntry<WaitTask, 2> miniCommonTable1[];
#endif

void StartMinigameWait(WaitTask* self) {
    OSResetStopwatch(self->stopwatch);
    OSStartStopwatch(self->stopwatch);
    self->remaining = self->duration;
}

s32 UpdateMinigameWait(WaitTask* self, StateEvent*) {
    OSStopStopwatch(self->stopwatch);
    f32 ticks = OSCheckStopwatch(self->stopwatch);
    ticks /= (*busClock / 4) / 1000;
    self->remaining -= ticks;
    OSResetStopwatch(self->stopwatch);
    if (self->remaining <= 0.0f) {
        self->remaining = 0.0f;
        self->duration = 0;
        self->state = 0;
        (self->*miniCommonTable1[self->state].enter)();
    } else {
        OSStartStopwatch(self->stopwatch);
    }
    return 0;
}
}

#ifndef AWL_HOST
struct CameraData {
    u8 data[0xB4];
};

struct CameraController;
extern CameraController* gFieldView;

struct CameraController : CameraData, Task, Singleton<CameraController, &gFieldView> {
    virtual ~CameraController() {}

    s32 BeginUpdate(u32 events);
};

struct MiniCameraTask : CameraController {
    ~MiniCameraTask();
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
};

MiniCameraTask::~MiniCameraTask() {}
#endif
