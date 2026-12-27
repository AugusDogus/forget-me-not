#ifndef GAME_ITEM_MENU_H
#define GAME_ITEM_MENU_H

#include "game/ChoiceMenu.h"

struct PagedMenu;
struct QuantityMenu;
struct MenuLines;
struct MenuTextBlock;

extern "C" {
void ClearItemMenuLines(MenuLines*);
void BeginOpeningAgcWindow(MenuFrame*);
void BeginClosingAgcWindow(MenuFrame*);
void HideMenuFrame(MenuFrame*);
void ConstructStandardItemMenuPanel(PagedMenu*);
void ConstructIdleItemMenuState(PagedMenu*);
}

struct MenuLines {
    virtual ~MenuLines() {
        ClearItemMenuLines(this);
    }

    u32 offset, count, blocks;
    MenuTextBlock* first;
};

struct MenuState {
    explicit MenuState(PagedMenu* menu) : menu(menu) {}

    virtual ~MenuState() = 0;
    virtual bool Open(s32, const u32*, s32, u8, s32, f32, f32) { return false; }
    virtual void Update() {}
    virtual void Draw() {}
    virtual bool IsIdle() const { return false; }

    PagedMenu* menu;
};

inline MenuState::~MenuState() {}

struct IdleState : MenuState {
    explicit IdleState(PagedMenu* owner) : MenuState(owner) {}

    virtual ~IdleState();
    virtual bool Open(s32 count, const u32* items, s32 selected, u8 cancel, s32 style, f32 x, f32 y);
    virtual bool IsIdle() const { return true; }
};

struct PagedMenu {
#ifdef AWL_HOST
    PagedMenu();
#endif
    virtual ~PagedMenu();
    u32 selected;
    u8 cancel;
    MenuLines lines;
#ifdef AWL_HOST
    u8 panel[sizeof(MenuPanel)] __attribute__((aligned(__alignof__(MenuPanel))));
    u8 state[sizeof(MenuState) + 3 * sizeof(MenuMarker)] __attribute__((aligned(__alignof__(MenuState))));
#else
    u8 panel[0x3C];
    u8 state[0x1DC];
#endif

    MenuPanel* Panel() {
        return reinterpret_cast<MenuPanel*>(panel);
    }

    MenuState* State() {
        return reinterpret_cast<MenuState*>(state);
    }
};

#endif
