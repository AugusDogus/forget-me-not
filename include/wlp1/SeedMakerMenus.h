#ifndef WLP1_SEED_MAKER_MENUS_H
#define WLP1_SEED_MAKER_MENUS_H

#include "game/NumberPicker.h"
#include "game/RucksackWindow.h"

// Both seed maker pages use a single rucksack category and return to the shelf.
struct SeedMakerMenu : RucksackMenu {
    virtual void SelectTab() {}
    virtual void ScrollTabs(s32) {}
    virtual void SelectHeldItem();
    virtual void UpdateWidgets();
    virtual void HandleControls(u32 repeat, u32 pressed);
    virtual void UpdateFocus() {}

    void BuildGrid(Agc& graphics, const AgcKey* keys, s32 category);
    void DrawGrid(NumberPicker* picker);
    void ReturnToShelf(s32 menu);
};

struct CropOutMenu : SeedMakerMenu {
    CropOutMenu();
    virtual void BuildSlots();
    virtual void DrawWidgets() { DrawGrid(NULL); }
    virtual void SelectItem();
    virtual void CancelSelection();
    virtual void FinishRequest(const s32& type, s32 offset);
    virtual void FinishClear(const s32& type);
};

struct SeedInMenu : SeedMakerMenu {
    SeedInMenu();
    virtual void BuildSlots();
    virtual void DrawWidgets() { DrawGrid(&quantity); }
    virtual void SelectItem();
    virtual void CancelSelection();
    virtual void FinishRequest(const s32& type, s32 offset);
    virtual void FinishClear(const s32& type);
    virtual s32 UpdateSelectionInput();

    s32 SelectSlot();
    void ConfirmQuantity();
    NumberPicker quantity;
    s32 item, amount, position;
};

#endif
