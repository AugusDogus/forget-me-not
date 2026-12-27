#ifndef GAME_ICON_GAUGE_H
#define GAME_ICON_GAUGE_H

#include "game/ConsoleItem.h"

struct GaugeBox {
    GaugeBox(s32, s32, s32, u32, u8, f32, f32, f32, f32, f32);

    virtual ~GaugeBox() {}

    f32 x, y, width, height, depth;
    s32 color;
    s32 mode;
    u8 field20[0x18];

    void Set(f32 x, f32 y, f32 width, f32 height, f32 depth) {
        this->x = x;
        this->y = y;
        this->width = width;
        this->height = height;
        this->depth = depth;
    }

    void Refresh();
};

template <class T> struct GaugeDraw : DrawTask {
    GaugeDraw(T* target) : target(target) {}

    virtual s32 Draw(u32);
    T* target;
};

struct IconGauge : ConsoleElement {
    IconGauge();
    virtual ~IconGauge();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* FramePass();

    Point position;
    f32 depth;
    f32 width;
    ConsoleItem icons[20];
    GaugeBox box;
    s32 count, value, limit;
    GaugeDraw<IconGauge> draw;
};

#endif
