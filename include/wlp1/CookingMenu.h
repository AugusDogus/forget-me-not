#ifndef WLP1_COOKING_MENU_H
#define WLP1_COOKING_MENU_H

#include "game/RucksackWindow.h"

struct CookingMenu : RucksackMenu {
    CookingMenu();
    virtual ~CookingMenu();
    virtual void FinishRequest(const s32& type, s32 offset);
    virtual void FinishClear(const s32& type);
    virtual void OnClose();
    virtual void SelectTab() {}
    virtual void ScrollTabs(s32) {}
    virtual void SelectItem();
    virtual void SelectHeldItem() {}
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleControls(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus() {}

    struct Label : MenuTextLabel {
        Label() : MenuTextLabel(0) {}
    };
    Label options[5];
    MenuTextBuffer labels[5];
    MenuIcon ingredients[3];
    s32 step;
    s32 ids[5];
    s32 index, total, category;
};

#endif
