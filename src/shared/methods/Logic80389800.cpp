#include "game/Memory.h"
#include "game/Rucksack.h"
#include "game/Storage.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/FacilitySupplies.h"
#include "game/QuantityMenu.h"

extern "C" {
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
extern SupplyInventory* gSaveGame;
extern const u8 facilitySupplySlotOrder[];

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

static inline Rucksack& GetRucksack() {
    return gSaveGame->pack;
}
#endif

extern const char lbl_1_data_7A28[];
extern const f32 lbl_8034AF5C;
extern const f32 lbl_8034AF60;

#ifdef AWL_HOST
bool TryOpenQuantityMenu(QuantityMenu*, s32, s32, s32, s8, f32, f32);

s32 OpenMiniSupplyQuantityMenu(MiniObjectFacility* self) {
    const s32 available = SupplyCount(self->menu->result);
    const s32 space = 99 - gSaveGame->rucksack.Quantity(SelectedSupply(self));
    const s32 limit = available < space ? available : space;
    self->quantity = new (lbl_1_data_7A28, 3013) QuantityMenu;
    return TryOpenQuantityMenu(self->quantity, limit, limit, 1, 1, lbl_8034AF5C, lbl_8034AF60);
#else
struct QuantitySelector {
    QuantitySelector();
    virtual ~QuantitySelector();
    u8 data[0x198];
};

s32 TryOpenQuantityMenu(QuantitySelector*, s32, s32, s32, s32, f32, f32);

static inline s32 SupplyCount(s32 selection) {
    AnimalSupplies& supplies = GetSupplies();
    return supplies.Quantity(supplies.Find(SupplyItem(selection)));
}

static inline s32 Capacity(SupplyFacility* self) {
    return 99 - GetRucksack().Quantity(SupplyItem(self->menu == NULL ? -1 : self->menu->selection));
}

s32 OpenMiniSupplyQuantityMenu(SupplyFacility* self) {
    s32 available = SupplyCount(self->menu == NULL ? -1 : self->menu->selection);
    s32 limit = Capacity(self);
    if (available < limit) {
        limit = available;
    }
    const s32 initial = limit;

    self->selector = new (lbl_1_data_7A28, 3013) QuantitySelector;
    return TryOpenQuantityMenu(self->selector, initial, limit, 1, 1, lbl_8034AF5C, lbl_8034AF60);
#endif
}
}
