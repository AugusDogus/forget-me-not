#include "game/Field.h"
#include "game/OrderCatalog.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

namespace FarmOrders {
struct MessageBuffer;

extern "C" {
#ifdef AWL_HOST
bool IsPoultryOrderKind(s32);
#else
s32 CountBirds(void*);
s32 IsPoultryOrderKind(s32);
extern u8* gSaveGame;
#endif
const u8* GetMessageText(void*, u32, u32);
MessageBuffer* AssignTextBufferMessage(MessageBuffer*, const u8*);
MessageBuffer* FormatOrderAnimalNameBySex(MessageBuffer*, const u8*, s32);
extern void* gMessageBank;

CatalogEntry orderCatalog[CatalogSize] = {
    // Livestock. Each cattle breed has male and female rows for three ages.
    {0, 0, 0, 0, 0x41, 0x13, 400, Sell},
    {0, 0, 0, 1, 0x41, 0x13, 500, Sell | Breed},
    {0, 4, 0, 0, 0x41, 0x13, 300, Buy | Sell},
    {0, 4, 0, 1, 0x41, 0x13, 400, Buy | Sell},
    {0, 8, 0, 0, 0x41, 0x13, 200, Sell},
    {0, 8, 0, 1, 0x41, 0x13, 300, Sell},

    {0, 2, 0, 0, 0x41, 0x14, 700, Sell},
    {0, 2, 0, 1, 0x41, 0x14, 800, Sell | Breed},
    {0, 6, 0, 0, 0x41, 0x14, 600, Buy | Sell},
    {0, 6, 0, 1, 0x41, 0x14, 700, Buy | Sell},
    {0, 10, 0, 0, 0x41, 0x14, 500, Sell},
    {0, 10, 0, 1, 0x41, 0x14, 600, Sell},

    {0, 1, 0, 0, 0x41, 0x15, 500, Sell},
    {0, 1, 0, 1, 0x41, 0x15, 600, Sell | Breed},
    {0, 5, 0, 0, 0x41, 0x15, 400, Buy | Sell},
    {0, 5, 0, 1, 0x41, 0x15, 500, Buy | Sell},
    {0, 9, 0, 0, 0x41, 0x15, 300, Sell},
    {0, 9, 0, 1, 0x41, 0x15, 400, Sell},

    {0, 3, 0, 0, 0x41, 0x16, 500, Sell},
    {0, 3, 0, 1, 0x41, 0x16, 600, Sell | Breed},
    {0, 7, 0, 0, 0x41, 0x16, 400, Buy | Sell},
    {0, 7, 0, 1, 0x41, 0x16, 500, Buy | Sell},
    {0, 11, 0, 0, 0x41, 0x16, 300, Sell},
    {0, 11, 0, 1, 0x41, 0x16, 400, Sell},
    {0, 12, 0, 0, 0x41, 0x17, 150, Buy | Sell},

    // Poultry.
    {0, 13, 0, 0, 0x41, 0x18, 90, Buy | Sell},
    {0, 14, 0, 1, 0x41, 0x18, 90, Buy | Sell},
    {0, 15, 0, 0, 0x41, 0x19, 30, Sell},
    {0, 16, 0, 0, 0x41, 0x1A, 100, Sell},
    {0, 17, 0, 0, 0x41, 0x1B, 60, Sell},

    // Breeding fees in cattle breed order.
    {0, 25, 0, 1, 0x41, 0x13, 250, Buy},
    {0, 25, 0, 1, 0x41, 0x14, 550, Buy},
    {0, 25, 0, 1, 0x41, 0x15, 350, Buy},
    {0, 25, 0, 1, 0x41, 0x16, 350, Buy},

    // Facility names, then the labels used on their order icons.
    {0, 18, 0, 0, 0x42, 0x0E, 3000, Buy},
    {0, 19, 0, 0, 0x42, 0x0F, 6000, Buy},
    {0, 21, 0, 0, 0x42, 0x0D, 250, Buy},
    {0, 22, 0, 0, 0x42, 0x00, 600, Buy},
    {0, 18, 0, 0, 0x42, 0x33, 3000, Buy},
    {0, 19, 0, 0, 0x42, 0x34, 6000, Buy},
    {0, 21, 0, 0, 0x42, 0x32, 250, Buy},
    {0, 22, 0, 0, 0x42, 0x31, 600, Buy},
};

s32 GetAnimalPurchasePrice(s32 kind) {
    const CatalogEntry& item = orderCatalog[kind];
    if (item.flags & Buy) {
        return item.PurchasePrice();
    }
    return 0;
}

s32 GetAnimalOrderSalePrice(s32 kind) {
    return orderCatalog[kind].SalePrice();
}

s32 GetLivestockSaleQuote(s32 kind) {
    return orderCatalog[kind].SalePrice();
}

s32 GetPoultrySaleQuote(s32 variant) {
    const CatalogEntry& item = orderCatalog[variant + FirstPoultry];
    return item.SalePrice();
}

static inline s32 BreedingPrice(u32 kind) {
    switch (kind) {
    case 1:
        return orderCatalog[FirstBreeding].PurchasePrice();
    case 7:
        return orderCatalog[FirstBreeding + 1].PurchasePrice();
    case 13:
        return orderCatalog[FirstBreeding + 2].PurchasePrice();
    case 19:
        return orderCatalog[FirstBreeding + 3].PurchasePrice();
    default:
        return 0;
    }
}

s32 GetBreedingOrderPrice(u32 kind) {
    return BreedingPrice(kind);
}

s32 GetBreedingFeeQuote(u32 kind) {
    return BreedingPrice(kind);
}

s32 GetFacilityPurchasePrice(s32 facility) {
    switch (facility) {
    case 0:
        return orderCatalog[FirstFacility].PurchasePrice();
    case 1:
        return orderCatalog[FirstFacility + 1].PurchasePrice();
    case 2:
        return orderCatalog[FirstFacility + 2].PurchasePrice();
    case 3:
        return orderCatalog[FirstFacility + 3].PurchasePrice();
    default:
        return 0;
    }
}

const CatalogEntry* GetAnimalCatalogEntry(s32 kind) {
    return &orderCatalog[kind];
}

const CatalogEntry* GetOwnedAnimalCatalogEntry(s32 kind) {
    return &orderCatalog[kind];
}

const CatalogEntry* GetPoultryCatalogEntry(s32 variant) {
    return &orderCatalog[FirstPoultry + variant];
}

const CatalogEntry* GetBreedingCatalogEntry() {
    return &orderCatalog[FirstBreeding];
}

static inline const CatalogEntry* FacilityInfo(s32 first, s32 facility) {
    switch (facility) {
    case 0:
        return &orderCatalog[first];
    case 1:
        return &orderCatalog[first + 1];
    case 2:
        return &orderCatalog[first + 2];
    case 3:
        return &orderCatalog[first + 3];
    default:
        return NULL;
    }
}

const CatalogEntry* GetFacilityCatalogEntry(s32 facility) {
    return FacilityInfo(FirstFacility, facility);
}

const CatalogEntry* GetFacilityLabelEntry(s32 facility) {
    return FacilityInfo(FirstFacilityLabel, facility);
}

MessageBuffer* GetOrderAnimalDisplayName(MessageBuffer* output, s32 kind) {
    const CatalogEntry& item = orderCatalog[kind];
    return FormatOrderAnimalNameBySex(output, GetMessageText(gMessageBank, item.messageBank, item.messageIndex),
                       kind);
}

MessageBuffer* GetFacilityOrderName(MessageBuffer* output, s32 facility) {
    const CatalogEntry& item = orderCatalog[FirstFacility + facility];
    AssignTextBufferMessage(output, GetMessageText(gMessageBank, item.messageBank, item.messageIndex));
    return output;
}

s32 CheckCoopOrderCapacity(s32* used) {
#ifdef AWL_HOST
    s32 count = CountBirds(&gSaveGame->animals);
    u8 pending = gSaveGame->statement.orders.data.purchase;
#else
    u8* save = gSaveGame + 0x10000;
    s32 count = CountBirds(gSaveGame + 0x27E60);
    u8 pending = Field<u8>(save, 0x1536);
#endif
    if (pending != 0x1F && static_cast<u8>(IsPoultryOrderKind(pending))) {
        ++count;
    }
    if (8 - count <= 0) {
        *used = count;
        return 4;
    }
#ifdef AWL_HOST
    if (gSaveGame->incubator.active) {
#else
    if (Field<u8>(gSaveGame, 0x124C0)) {
#endif
        ++count;
    }
    if (8 - count <= 0) {
        *used = count;
        return 5;
    }
    *used = count;
    return 0;
}
}
} // namespace FarmOrders
