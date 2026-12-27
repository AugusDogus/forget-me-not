#ifndef GAME_SKY_TASKS_H
#define GAME_SKY_TASKS_H

#include "dolphin/mtx.h"
#include "game/Task.h"

struct SkySample : ListNode<SkySample> {
    SkySample();
    virtual ~SkySample();
    virtual void Read() = 0;
    bool Ready();
    void Submit(s32 x, s32 y);

    u16 x, y;
    bool ready;
};

struct SkyDepth : SkySample {
    virtual ~SkyDepth() {}

    virtual void Read();
    u32 depth;
};

struct Visibility {
    Visibility(u32 limit) {
        minimum = 0;
        maximum = limit;
        value = 0;
        if (value < minimum)
            value = minimum;
        else if (maximum < value)
            value = maximum;
    }

    void Advance(bool visible, SkyDepth& sample) {
        if (visible && sample.Ready() && sample.depth >= 0xFFFFFF) {
            if (value < maximum)
                ++value;
        } else {
            if (minimum < value)
                --value;
        }
    }

    u32 value, maximum, minimum;
};

struct SunTask : Task {
    SunTask();
    virtual ~SunTask();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    void DrawSun(Vec* position, f32 intensity);

    SkyDepth sample;
    Visibility visibility;
};

struct BeginSkyOverlay : DrawTask {
    virtual ~BeginSkyOverlay();
    virtual s32 Draw(u32);
};

struct EndSkyOverlay : DrawTask {
    virtual ~EndSkyOverlay();
    virtual s32 Draw(u32);
};

struct SunRays : DrawTask {
    enum { Count = 20 };

    struct Ray {
        f32 angle, length, phase;
    };

    SunRays();
    virtual ~SunRays();
    s32 Draw(u32);
    void Reset();
    void Set(const Vec* center, f32 amount);
    void Advance();
    void Tip(Vec* point, s32 index);
    void Base(Vec* point, s32 index, f32 angle);

    Ray& At(s32 index) {
        return rays[index % Count];
    }

    Ray rays[Count];
    u32 frame;
    bool enabled;
    Vec position;
    f32 strength;
};

struct SunFlare : DrawTask {
    virtual ~SunFlare();
    virtual s32 Draw(u32);
    void Reset();
    void Set(const Vec* center, f32 amount);

    bool enabled;
    Vec position;
    f32 strength;
};

struct SunGlare : DrawTask {
    virtual ~SunGlare();
    virtual s32 Draw(u32);
    void Reset();
    void Set(f32 amount);

    bool enabled;
    f32 strength;
};

struct MoonGlow : DrawTask {
    virtual ~MoonGlow();
    virtual s32 Draw(u32);
    void Reset();
    void Set(const Vec* center, f32 amount);

    bool enabled;
    Vec position;
    f32 strength;
};

struct MoonTask : Task {
    MoonTask();
    virtual ~MoonTask();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    void DrawMoon(Vec* position);

    u32 frame;
    SkyDepth sample;
    Visibility visibility;
};

extern "C" {
extern BeginSkyOverlay* beginOverlay;
extern EndSkyOverlay* endOverlay;
extern SunRays* sunRays;
extern SunFlare* sunFlare;
extern SunGlare* sunGlare;
extern MoonGlow* moonGlow;
}

#endif
