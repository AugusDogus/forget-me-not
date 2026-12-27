#ifndef GAME_ORDER_CATALOG_H
#define GAME_ORDER_CATALOG_H

#include "dolphin/types.h"

namespace FarmOrders {
enum CatalogIndex {
    FirstPoultry = 25,
    FirstBreeding = 30,
    FirstFacility = 34,
    FirstFacilityLabel = 38,
    CatalogSize = 42
};

enum CatalogFlags {
    Buy = 1,
    Sell = 2,
    Breed = 4
};

struct CatalogEntry {
    u16 root;
    u16 group;
    u8 frame;
    u8 female;
    u8 messageBank;
    s32 messageIndex;
    s32 price;
    u32 flags;

    s32 PurchasePrice() const {
        return price * 10;
    }

    s32 SalePrice() const {
        if (flags & Sell) {
            return price * 5;
        }
        return 0;
    }
};

extern "C" CatalogEntry orderCatalog[CatalogSize];
} // namespace FarmOrders

#endif
