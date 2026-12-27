#ifndef GAME_FACILITY_SUPPLIES_H
#define GAME_FACILITY_SUPPLIES_H

#include "game/ChoiceMenu.h"
#include "game/RoomFacility.h"
#include "game/SaveGame.h"

extern "C" const u8 facilitySupplySlotOrder[];

// The menu omits empty slots. Its row number is not a storage index.
static inline s32 SupplyItem(s32 row) {
    const AnimalSupplies& stock = gSaveGame->supplies;
    for (u32 i = 0; i < 3; ++i) {
        const u32 slot = facilitySupplySlotOrder[i];
        if (!stock.Depleted(slot) && row-- == 0) {
            return stock.Item(slot);
        }
    }
    return NoItem;
}

static inline s32 SelectedSupply(const FacilityObject* self) {
    return self->menu ? SupplyItem(self->menu->result) : NoItem;
}

static inline s32 SupplyCount(s32 row) {
    const AnimalSupplies& stock = gSaveGame->supplies;
    const s32 item = SupplyItem(row);
    return item == NoItem ? 0 : stock.Quantity(stock.Find(item));
}

#endif
