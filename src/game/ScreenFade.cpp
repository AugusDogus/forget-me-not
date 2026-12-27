#include "game/ScreenFade.h"
#include "game/Frame.h"

ScreenFade::~ScreenFade() {}

s32 ScreenFade::BeginUpdate(u32) {
    f32 t;
    switch (phase) {
    case Inactive:
        return 0;
    case Fading:
        t = duration == 0.0f ? 1.1f : (GetFrameTime() - startTime) / duration;
        // At exactly the deadline the last color is still an active fade.
        if (t > 1.0f) {
            if (hold) {
                phase = Holding;
            } else {
                phase = Inactive;
                static_cast<ScheduledTask*>(this)->Unlink();
            }
        }
        break;
    case Holding:
        t = 1.0f;
        break;
    }
    // Queue the final draw even when this update removed the scheduled link.
    Interpolate(color, start, target, t > 1.0f ? 1.0f : t);
    gTasks->DrawQueue::Register(this, drawPriority);
    return 0;
}

void ScreenFade::Interpolate(GXColor& out, GXColor from, GXColor to, f32 t) {
    f32 left = 1.0f - t;
    out.r = from.r * left + to.r * t;
    out.g = from.g * left + to.g * t;
    out.b = from.b * left + to.b * t;
    out.a = from.a * left + to.a * t;
}

inline void ScreenFade::Begin(GXColor from, GXColor to, f32 seconds, bool keep, bool overlay) {
    phase = Inactive;
    static_cast<ScheduledTask*>(this)->Unlink();
    start = from;
    target = to;
    phase = Fading;
    duration = 1000.0f * seconds;
    startTime = GetFrameTime();
    hold = keep;
    if (overlay) {
        drawPriority = 0xDFFF;
    } else {
        drawPriority = 0xCFFE;
    }
    gTasks->Register(this, 0x10000);
}

void ScreenFade::Start(GXColor from, GXColor to, f32 seconds, bool keep, bool overlay) {
    Begin(from, to, seconds, keep, overlay);
}

void ScreenFade::Start(GXColor to, f32 seconds, bool keep, bool overlay) {
    Start(target, to, seconds, keep, overlay);
}

bool ScreenFade::IsFading() const {
    return phase == Fading;
}

s32 ScreenFade::Tick(u32) {
    return 0;
}

s32 ScreenFade::EndUpdate(u32) {
    return 0;
}
