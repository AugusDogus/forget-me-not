#ifndef GAME_MENUANCHOR_H
#define GAME_MENUANCHOR_H

#include "game/Virtual.h"

struct TaskManager;
struct DrawTask;

struct MenuPoint {
    f32 x, y;
};

struct MenuWidget : VirtualPrefix<4> {
    virtual void SetPosition(MenuPoint&) = 0;
    virtual void GetPosition(MenuPoint&) = 0;
    virtual void SetDepth(f32) = 0;
    virtual void SetMode(s32);
    virtual bool Update(TaskManager*);
    virtual DrawTask* GetPass0();
    virtual DrawTask* GetPass1();
    virtual DrawTask* GetPass2();
    virtual DrawTask* GetPass3();
    virtual DrawTask* GetPass4();
    virtual DrawTask* GetPass5();
};

struct MenuAnchor : MenuWidget {
    MenuAnchor();
    virtual void SetPosition(MenuPoint&);
    virtual void GetPosition(MenuPoint&);
    virtual void SetDepth(f32);
    virtual ~MenuAnchor();

    f32 x, y;
    f32 depth;
};

#endif
