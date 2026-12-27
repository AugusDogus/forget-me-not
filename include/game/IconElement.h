#ifndef GAME_ICON_ELEMENT_H
#define GAME_ICON_ELEMENT_H

#include "game/MenuRenderer.h"

struct IconElement : ConsoleElement {
    enum { FadeFlag = 2 };

    IconElement(s32, Agc*, u16, u16, u8, AgcFrame*);
    virtual ~IconElement();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 frames, speed;
    bool fadeOut, visible, steady;
    MenuDrawTask<IconElement> task;
};

#endif
