#include "game/ScreenEffect.h"
#include "game/Memory.h"

ScreenEffectTask* gScreenEffects;
static char effectSource[] = "ScreenEffect.cpp";

ScreenEffectTask::ScreenEffectTask()
    : Singleton<ScreenEffectTask, &gScreenEffects>(this), buffer(0), capacity(0), refs(0) {}

void ScreenEffectTask::Start(int index) {
    ScreenEffect* effect = Effect(index);
    effect->Start();
    gTasks->Register(effect, 0xFFFF);
}

void ScreenEffectTask::Stop(int index) {
    ScreenEffect* effect = Effect(index);
    effect->Stop();
    static_cast<ScheduledTask*>(effect)->Unlink();
}

u8* ScreenEffectTask::Acquire(u32 bytes) {
    // Simultaneous effects use the same 320 x 224 capture buffer.
    if (!refs) {
        buffer = new (effectSource, 210) u8[bytes];
        capacity = bytes;
    }
    ++refs;
    return buffer;
}

void ScreenEffectTask::Release() {
    if (--refs <= 0) {
        refs = 0;
        delete[] buffer;
        buffer = 0;
    }
}

ScreenEffect* ScreenEffectTask::Effect(int index) {
    switch (index) {
    case 0:
        return &blur;
    case 1:
        return &blackout;
    case 2:
        return &mush;
    default:
        return 0;
    }
}
