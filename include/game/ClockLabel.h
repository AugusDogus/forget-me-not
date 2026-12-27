#ifndef GAME_CLOCK_LABEL_H
#define GAME_CLOCK_LABEL_H

#include "game/MenuRenderer.h"

struct ClockLabel : ConsoleElement {
    ClockLabel(s32, s32);
    virtual ~ClockLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass() { return &task; }
    virtual void SetPosition(const Point* point) { position = *point; }
    virtual void GetPosition(Point* point) { *point = position; }
    virtual void SetDepth(f32);

    MenuTextLabel periodLabel, hourLabel, minuteLabel;
    Point position;
    f32 depth;
    bool morning;
    u32 hour, minute;
    MenuDrawTask<ClockLabel> task;
    const u8 *am, *pm, *digits;
};

#endif
