#ifndef GAME_INVENTORY_SAVE_H
#define GAME_INVENTORY_SAVE_H

#include "game/SaveEntry.h"
#include "dolphin/types.h"

struct SupplyStock : virtual SaveEntry {
    SupplyStock();
    virtual ~SupplyStock();
    virtual void Serialize(void*);

    s8 counts[3];
};

struct SavedTools : virtual SaveEntry {
    SavedTools();
    virtual ~SavedTools();
    virtual void Serialize(void*);
    u8 flags[22];
};

struct SavedDishes : virtual SaveEntry {
    SavedDishes();
    virtual ~SavedDishes();
    virtual void Serialize(void*);
    void Clear();

    s8 made[10];
};

#endif
