#ifndef GAME_SCREEN_FADE_H
#define GAME_SCREEN_FADE_H

#include "dolphin/gx/GXStruct.h"
#include "game/Task.h"

struct ScreenFade : Task {
    enum Phase { Inactive, Fading, Holding };

    ScreenFade() : duration(0.0f), phase(Inactive), drawPriority(0xCFFE) {
        GXColor from = { 0, 0, 0, 0 };
        start = from;
        GXColor to = { 0, 0, 0, 0 };
        target = to;
    }

    virtual ~ScreenFade();
    s32 BeginUpdate(u32 events);
    s32 EndUpdate(u32 events);
    s32 Tick(u32 events);
    s32 Draw(u32 events);

    void Interpolate(GXColor& out, GXColor from, GXColor to, f32 t);
    void Begin(GXColor from, GXColor to, f32 seconds, bool keep, bool overlay);
    void Start(GXColor from, GXColor to, f32 seconds, bool keep, bool overlay);
    void Start(GXColor to, f32 seconds, bool keep, bool overlay);
    bool IsFading() const;

    GXColor start, target, color;
    f32 duration;
    u32 startTime;
    Phase phase;
    bool hold;
    u32 drawPriority;
};

#endif
