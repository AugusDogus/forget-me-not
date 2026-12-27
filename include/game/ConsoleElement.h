#ifndef GAME_CONSOLE_ELEMENT_H
#define GAME_CONSOLE_ELEMENT_H

#include "game/Task.h"

struct Point {
    f32 x, y;
};

struct ConsoleElement {
    u8 state[4];
    virtual void SetPosition(const Point*) = 0;
    virtual void GetPosition(Point*) = 0;
    virtual void SetDepth(f32) = 0;
    virtual void SetState(s32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* FirstPass();
    virtual DrawTask* FramePass();
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();
    virtual DrawTask* FourthPass();
    virtual DrawTask* FifthPass();
};

#endif
