#ifndef WLP1_BREEDING_MENU_H
#define WLP1_BREEDING_MENU_H

#include "game/RucksackWindow.h"

struct BreedingMenu : RucksackMenu {
    BreedingMenu();
    virtual void FinishRequest(const s32& type, s32 offset);
    virtual void FinishClear(const s32& type);
    virtual void OnClose();
    virtual void SelectTab() {}
    virtual void ScrollTabs(s32) {}
    virtual void SelectItem();
    virtual void SelectHeldItem() {}
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus() {}

    enum Step { First, Second };
    void SetStep(Step index);
    MenuIcon inputs[2];
    Step step;
};

#endif
