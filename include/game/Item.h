#ifndef GAME_ITEM_H
#define GAME_ITEM_H

#include "dolphin/types.h"

enum ItemId {
    NoItem = 0,
    FirstSeed = 283,
    FirstTreeSeed = 1003,
    LastTreeSeed = 1074,
    LastItem = 1324
};

enum ItemCategoryId {
    Produce = 8,
    Seed = 9
};

struct ItemSlot {
#ifdef AWL_HOST
    // Saves include all four bytes, even when a slot is empty.
    ItemSlot() : item(NoItem), quantity(0), field03(0) {}
#endif
    s16 item;
    s8 quantity;
    u8 field03;
};

struct ItemInfo {
    u8 category;
    u8 group;
    u8 icon;
    u8 field03;
    s16 model[2];
    s16 field08[2];
    s16 price;
    s16 field0E;
    s16 field10;
    u8 field12[4];
    s16 field16;
    u8 field18[4];
    u32 flags;
    u32 field20;
};

extern const ItemInfo itemTable[LastItem + 1];

#endif
