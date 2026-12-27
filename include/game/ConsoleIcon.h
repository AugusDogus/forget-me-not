#ifndef GAME_CONSOLE_ICON_H
#define GAME_CONSOLE_ICON_H

#include "game/Agc.h"
#include "game/ConsoleElement.h"

struct MenuIconKey {
    u8 root, group, animated;
};

extern "C" MenuIconKey menuIconKeys[];

struct ConsoleIcon {
    ConsoleIcon(s32, f32);
    virtual void Draw();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual void SetScale(f32);
    virtual void SetScale(f32, f32);
    virtual void Show(bool);
    virtual void Select(s32);
    virtual void GetOffset(Point*);
    virtual u8 RootIndex();
    virtual u8 GroupIndex();

    u32 id;
    f32 depth;
    bool visible;
    AgcGroup group;
    AgcAnimation animation;
};

struct Overlay : ConsoleIcon, ConsoleElement {
    Overlay(s32 number, f32 depth) : ConsoleIcon(number, depth) {}

    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    void SetState(s32);
};

#endif
