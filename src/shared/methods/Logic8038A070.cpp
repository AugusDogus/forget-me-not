#include "game/Rucksack.h"
#include "game/Storage.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/FacilitySupplies.h"
#else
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
#endif

extern "C" {
extern void* gDialogTask;
#ifndef AWL_HOST
extern SupplySave* gSaveGame;
#endif

#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

#ifndef AWL_HOST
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
#endif

s32 OpenMiniSupplyCapacityWarning(MiniObjectFacility* self) {
#ifdef AWL_HOST
    s32 message = gSaveGame->rucksack.HasItem(SelectedSupply(self)) ? 0x1EF : 0x1F0;
#else
    SupplyMenu* menu = Field<SupplyMenu*>(self, 0xD8);
    s32 message = !gSaveGame->Bag().HasItem(SupplyItem(menu == NULL ? -1 : menu->selection))
                      ? 0x1F0
                      : 0x1EF;
#endif
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}
}
