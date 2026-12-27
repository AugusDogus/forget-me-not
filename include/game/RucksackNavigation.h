#ifndef GAME_RUCKSACK_NAVIGATION_H
#define GAME_RUCKSACK_NAVIGATION_H

#include "dolphin/types.h"

// The rucksack and the item selection menus copy the same button definitions.
// Each screen attaches its own item and tab widgets to the copy.
struct RucksackButton {
    enum Index { Hand = 32, LeftEdge, RightEdge, Count, CurrentTab = 37 };
    enum LabelKind { ItemLabel, FixedLabel };

    typedef void (*Action)(void* menu, RucksackButton* button);

    u8 id;
    void* icon;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ;
    Action prevPage, nextPage;
    void (*scroll)(void* menu, s32 direction, RucksackButton* button);
    void (*focus)(void* menu, void* icon, bool selected);
    u8 labelKind;
    u16 label;
    u16 help;
};

extern "C" {
void SelectRucksackTab(void*, RucksackButton*);
void ScrollRucksackTabs(void*, s32, RucksackButton*);
void SelectRucksackItem(void*, RucksackButton*);
void SelectHeldItem(void*, RucksackButton*);
void CancelRucksackSelection(void*, RucksackButton*);
void PreviousRucksackPage(void*, RucksackButton*);
void NextRucksackPage(void*, RucksackButton*);
void FocusRucksackItem(void*, void*, bool);
void ShowRucksackHelp(void*, RucksackButton*);
void IgnoreRucksackAction(void*, RucksackButton*);
void IgnoreRucksackFocus(void*, void*, bool);

extern RucksackButton rucksackNavigation[RucksackButton::Count];
}

#endif
