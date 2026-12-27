#include "game/Rucksack.h"
#include "game/Storage.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

struct SupplySave {
    u8 header[0x50];
    Rucksack bag;

    const Rucksack& Bag() const {
        return bag;
    }

    const AnimalSupplies& Supplies() const {
        return Field<AnimalSupplies>(this, 0x118B4);
    }
};

extern "C" {
extern void* gDialogTask;
extern SupplySave* gSaveGame;

s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);

static inline u32 SupplyIndex(u32 i) {
    return facilitySupplySlotOrder[i];
}

static inline s32 SupplyItem(s32 selection) {
    const SupplySave* save = gSaveGame;
    u32 i = 0;
    s32 available = 0;
    for (; i < 3; ++i) {
        const u32 slot = SupplyIndex(i);
        if (!save->Supplies().Depleted(slot) && available++ == selection) {
            return save->Supplies().Item(slot);
        }
    }
    return 0;
}

s32 OpenMiniSupplyCapacityWarning(MiniObjectFacility* self) {
    SupplyMenu* menu = Field<SupplyMenu*>(self, 0xD8);
    s32 message = !gSaveGame->Bag().HasItem(SupplyItem(menu == NULL ? -1 : menu->selection))
                      ? 0x1F0
                      : 0x1EF;
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}
}
