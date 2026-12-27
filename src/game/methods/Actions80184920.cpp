#include "game/Task.h"

struct WindowTimer {
    u32 current;
    u32 end;
    u32 start;
    u32 duration;

    void SetRange(u32 first, u32 last) {
        if (first < last) {
            start = first;
            end = last;
        } else {
            start = last;
            end = first;
        }
    }

    u32 SetCurrent(u32 time) {
        current = time;
        u32 value = current;
        if (value < start) {
            current = start;
        } else if (end < value) {
            current = end;
        }
        return value;
    }
};

#ifdef AWL_HOST
#include "game/ScriptState.h"
#else
struct ScriptState {
    virtual ~ScriptState();
    u8 data[0x4D8];
};

struct ScriptTask : ScriptState, Task {
    u32 priority;
    s32 status;
};
#endif

struct SoundStudio;

extern "C" {
void __dl__FPv(void*);
u32 GetFrameClockMilliseconds();
extern TaskManager* gTasksAlias;
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
s32 RunScriptUntilYield(void*);
void SetEffectsMasterVolume(SoundStudio*, s32, s32);
void SetMusicMasterVolume(SoundStudio*, s32, s32);
void sndQuit();
void sndSilence();

u32 StartWindowTimer(WindowTimer* timer) {
    u32 now = GetFrameClockMilliseconds();
    timer->SetRange(now, now + timer->duration);
    return timer->SetCurrent(now);
}

u32 FinishWindowTimer(WindowTimer* timer) {
    u32 now = GetFrameClockMilliseconds();
    u32 finish = now + timer->duration;
    timer->SetRange(now, finish);
    return timer->SetCurrent(finish);
}

u32 SetScriptDrawPriority(ScriptTask* self, u32 priority) {
    u32 previous = self->priority;
    self->priority = priority;
    return previous;
}

s32 BeginScriptTaskUpdate(ScriptTask* self) {
    if (self->status == 1) {
        if (RunScriptUntilYield(self) == 0) {
            self->status = 0;
        } else if (self->priority != 0) {
            RegisterDrawTask(*gTasksAlias, self, self->priority);
        }
    }
    return 0;
}

SoundStudio* DestroySoundStudio(SoundStudio* studio, s16 deleteFlag) {
    if (studio) {
        sndSilence();
        sndQuit();
        if (deleteFlag > 0) {
            __dl__FPv(studio);
        }
    }
    return studio;
}

void SetMusicAndEffectsVolume(SoundStudio* studio, s32 volume, s32 duration) {
    SetEffectsMasterVolume(studio, volume, duration);
    SetMusicMasterVolume(studio, volume, duration);
}
}
