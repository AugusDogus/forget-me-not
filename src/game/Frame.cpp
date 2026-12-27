#include "game/Frame.h"
#include "dolphin/os.h"

static u32 frameCount;
static u32 elapsedMilliseconds;
static u32 lastTick;
static u32 frameInterval = 1;

u32 GetFrameCount() {
    return frameCount;
}

u32 GetFrameTime() {
    return elapsedMilliseconds;
}

void AdvanceFrame() {
    ++frameCount;
    elapsedMilliseconds += 1000.0f * frameInterval / 60.0f;
    u32 now = OSGetTick();
#ifdef AWL_HOST
    const u32 busClock = __OSBusClock;
#else
    const u32 busClock = *reinterpret_cast<volatile u32*>(0x800000F8);
#endif
    lastTick = now / ((busClock / 4) / 1000);
}

void SetFrameInterval(u32 interval) {
    frameInterval = interval;
}
