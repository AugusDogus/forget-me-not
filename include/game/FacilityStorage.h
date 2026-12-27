#ifndef GAME_FACILITY_STORAGE_H
#define GAME_FACILITY_STORAGE_H

#include "game/SaveGame.h"

// The barn methods and the save record share the same stall layout.
extern "C" Barn* GetEventBarn(SaveGame*);
extern "C" const s32 facilityItemBoxChoices[4];

static inline s32 FacilityFeedLevel() {
    FeedStock stock;
    stock.amount = gSaveGame->coopFeed.feed.value;
    return stock.Level();
}

static inline s32 FacilityBoxItem(s32 selection) {
    for (u32 i = 0; i < 4; ++i) {
        const s32 item = facilityItemBoxChoices[i];
        if (gSaveGame->collectionBox.Quantity(item) && selection-- == 0) {
            return item;
        }
    }
    return 0;
}

#endif
