#include "game/Rucksack.h"
#include "game/Storage.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/FacilitySupplies.h"
#include "game/FacilityMenu.h"

extern "C" {
bool TransferMiniSuppliesToRucksack(MiniObjectFacility* self) {
    const s32 item = SelectedSupply(self);
    SetDialogueArgument(gDialogTask, 0, item);
    ShowFacilityPrompt(0x1F2);

    const s32 amount = self->quantity->value;
    delete self->quantity;
    self->quantity = NULL;
    AnimalSupplies& stock = gSaveGame->supplies;
    stock.Add(stock.Find(item), -amount);
    return gSaveGame->rucksack.Change(item, amount);
#else
struct SupplyInventory {
    u8 data[0x50];
    Rucksack pack;
    u8 other[0x118B4 - 0x50 - sizeof(Rucksack)];
    AnimalSupplies supplies;
};

struct SupplyMenu {
    SupplyMenu();
    virtual ~SupplyMenu();
    s32 selection;
    u8 fields[0x144];
};

struct QuantitySelector;

struct SupplyFacility : MiniObjectFacility {
    SupplyMenu* menu;
    QuantitySelector* selector;
};

extern "C" {
extern void* gDialogTask;
extern SupplyInventory* gSaveGame;
extern const u8 facilitySupplySlotOrder[];

s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void SetDialogueArgument(void*, s32, s32);

static inline AnimalSupplies& GetSupplies() {
    SupplyInventory* game = gSaveGame;
    return game->supplies;
}

static inline s32 SupplyItem(s32 selection) {
    AnimalSupplies& supplies = GetSupplies();
    s32 slot;
    u32 i = 0;
    s32 available = 0;
    // The menu only counts stocked slots, in display order.
    for (; i < 3; ++i) {
        slot = facilitySupplySlotOrder[i];
        if (!supplies.Depleted(slot) && available++ == selection) {
            return supplies.Item(slot);
        }
    }
    return NoItem;
}

static inline void* GetDialog() {
    return gDialogTask;
}

s32 GetQuantityMenuValue(const QuantitySelector*);

struct QuantitySelector {
    QuantitySelector();
    virtual ~QuantitySelector();
    u8 data[0x198];
};

static inline s32 ReadAmount(const QuantitySelector* selector) {
    if (selector == NULL) {
        return -1;
    } else {
        return GetQuantityMenuValue(selector);
    }
}

bool TransferMiniSuppliesToRucksack(SupplyFacility* self) {
    void* dialog = GetDialog();
    SetDialogueArgument(dialog, 0, SupplyItem(self->menu == NULL ? -1 : self->menu->selection));
    TryOpenDialogueWindow(dialog, 1, 0x33, 0x1F2, -1, 0x70, 0, 0);

    SupplyInventory* game = gSaveGame;
    AnimalSupplies& supplies = GetSupplies();
    s32 item = SupplyItem(self->menu == NULL ? -1 : self->menu->selection);
    s32 amount = ReadAmount(self->selector);
    delete self->selector;
    self->selector = NULL;
    supplies.Add(supplies.Find(item), -amount);
    return game->pack.Change(item, amount);
#endif
}
}
