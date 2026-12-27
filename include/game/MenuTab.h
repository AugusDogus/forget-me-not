#ifndef GAME_MENU_TAB_H
#define GAME_MENU_TAB_H

#include "game/Agc.h"
#include "game/ConsoleElement.h"

template <class T, int Pass = 0> struct MenuDraw : DrawTask {
    MenuDraw(T* value) : owner(value) {}

    T* owner;
    virtual s32 Draw(u32);
};

struct MenuTab : ConsoleElement {
    MenuTab();
    virtual ~MenuTab();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    void Set(Agc* data, u32 root, u32 index);

    void SetSelected(bool value) {
        selected = value;
    }

    Point position;
    f32 depth;
    Agc* resource;
    AgcGroup group;
    u32 root, index;
    bool selected;
    MenuDraw<MenuTab> draw;
};

#endif
