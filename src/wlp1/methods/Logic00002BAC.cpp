#include "game/RucksackPages.h"

#ifdef AWL_HOST
#include "dolphin/pad.h"
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp1/SeedMakerMenus.h"

extern "C" {
void* GetMenuItemSelection(void*, s32*, s32*);
void UpdateMenuArrowAnimation(IconElement*);
void UpdateConsoleItemAnimation(ConsoleItem*);
}

CropOutMenu::CropOutMenu() {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
    Focus(selected->icon, true);
    Queue(0, 0, 0);
}

SeedInMenu::SeedInMenu() : position(0) {
    GetMenuItemSelection(gRuntimeState, &item, &amount);
    BuildSlots();
    if (SelectSlot() == -1) {
        UpdateItems();
        Select(0);
    }
    Focus(selected->icon, true);
    UpdatePageArrows();
    Queue(1, 0, 0);
}

void SeedMakerMenu::UpdateWidgets() {
    UpdateMenuArrowAnimation(&left);
    UpdateMenuArrowAnimation(&right);
    UpdateConsoleItemAnimation(&cursor);
}

void SeedMakerMenu::HandleControls(u32 repeat, u32 pressed) {
    // The rucksack's map and Start shortcuts are unavailable while transferring items.
    if ((pressed & PAD_BUTTON_X) && !(pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
        selected->buttonX(this, selected);
    } else {
        RucksackMenu::HandleControls(repeat, pressed & ~(PAD_BUTTON_X | PAD_BUTTON_START));
    }
}

void SeedMakerMenu::SelectHeldItem() {
    PlaySoundEffect(sound, 2, NULL);
}

void SeedMakerMenu::ReturnToShelf(s32 menu) {
    transition.current = menu;
    transition.destination = 8;
    transition.savedCursor = 0;
    phase = StartFadeOut;
}
#endif

namespace RucksackPages {
#ifndef AWL_HOST
extern "C" {
s32 SelectSeedInRucksackSlot(Storage*);
void* GetMenuItemSelection(void*, s32*, s32*);
extern void* gRuntimeState;
}
#endif

Digsite::~Digsite() {}
#ifndef AWL_HOST
Storage::~Storage() {}
Inventory::~Inventory() {}
Cooking::~Cooking() {}
Breeding::~Breeding() {}

Inventory::Inventory() : group(tabs, 7) {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
    Focus(selected->icon, true);
    Queue(0, 0, 0);
}

Breeding::Breeding() : step(0) {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
}

Storage::Storage() : group(tabs, 7), position(0) {
    GetMenuItemSelection(gRuntimeState, &item, &amount);
    BuildSlots();
    if (SelectSeedInRucksackSlot(this) == -1) {
        UpdateItems();
        Select(0);
    }
    Focus(selected->icon, true);
    UpdatePageArrows();
    Queue(1, 0, 0);
}
#endif
} // namespace RucksackPages
