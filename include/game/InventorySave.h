#ifndef GAME_INVENTORY_SAVE_H
#define GAME_INVENTORY_SAVE_H

#include "game/SaveEntry.h"
#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/Storage.h"
#include "game/ToolRack.h"
#endif

#ifdef AWL_HOST
struct SupplyStock : virtual SaveEntry, AnimalSupplies {
#else
struct SupplyStock : virtual SaveEntry {
#endif
    SupplyStock();
    virtual ~SupplyStock();
    virtual void Serialize(void*);

#ifndef AWL_HOST
    s8 counts[3];
#endif
};

#ifdef AWL_HOST
struct SavedTools : virtual SaveEntry, ToolRack {
#else
struct SavedTools : virtual SaveEntry {
#endif
    SavedTools();
    virtual ~SavedTools();
    virtual void Serialize(void*);
#ifndef AWL_HOST
    u8 flags[22];
#endif
};

struct SavedDishes : virtual SaveEntry {
    SavedDishes();
    virtual ~SavedDishes();
    virtual void Serialize(void*);
    void Clear();

    s8 made[10];
};

#endif
