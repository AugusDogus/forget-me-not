#include "game/RucksackPages.h"

namespace RucksackPages {
extern "C" {
s32 SelectSeedInRucksackSlot(Storage*);
void* GetMenuItemSelection(void*, s32*, s32*);
extern void* gRuntimeState;
}

Digsite::~Digsite() {}
Storage::~Storage() {}
Inventory::~Inventory() {}
#ifndef AWL_HOST
Cooking::~Cooking() {}
#endif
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
} // namespace RucksackPages
