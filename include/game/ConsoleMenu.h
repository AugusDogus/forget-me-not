#ifndef GAME_CONSOLEMENU_H
#define GAME_CONSOLEMENU_H

#include "game/OrderSlots.h"

struct MenuRequest;

struct MenuDialog {
    MenuDialog();
    virtual ~MenuDialog();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};

struct MenuText {
    MenuText();
    ~MenuText();
    u8 data[12];
};

struct MenuLabelStyle {
    virtual ~MenuLabelStyle() {}

    u8 data[0x5C];
};

struct MenuLabelBase : IconPicture {
    MenuLabelBase();
    virtual ~MenuLabelBase() {}

    MenuText text;
    IconLabel caption;
    MenuLabelStyle style;
    IconDraw<2> draw;
};

struct MenuLabel : MenuLabelBase {
    MenuLabel();

    virtual ~MenuLabel() {}

    MenuText label;
    u32 data;
};

#endif
