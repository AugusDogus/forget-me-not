#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/FrameEvents.h"
#include "game/ObjectBoxStorage.h"
#include "dolphin/types.h"

struct OrderFlagData {
    u8 prefix[0x207C];
    PackedArray flags;
};

extern "C" {
extern u8* gRuntimeState;
extern void* gEventManager;
extern u8* gSaveGame;

static inline u8* ActiveOrder() {
    OrderFlagData* save = reinterpret_cast<OrderFlagData*>(gSaveGame + 0x10000);
    if (Field<s32>(gEventManager, 0x4574) != 2 && !save->flags.Get(0x37) && !save->flags.Get(0x39)) {
        return gRuntimeState + 0x6C;
    }
    return gSaveGame + 0x11568;
}

bool HasPendingAnimalSale(void*) {
    return Field<s8>(ActiveOrder(), 0x2DF) != -1;
}

s32 GetAnimalIdForSaleOrder(void*) {
    u8* order = ActiveOrder();
    s32 id = -1;
    if (Field<s8>(order, 0x2DF) != -1) {
        id = Field<s8>(order, 0x2DF);
    }
    return id;
}

static inline s32 PartnerId(s32 which) {
    u8* order = ActiveOrder();
    s32 id = -1;
    if (Field<s8>(order, 0x2F0) != -1) {
        switch (which) {
        case 1:
            id = Field<s8>(order, 0x2F0);
            break;
        case 0:
            id = Field<s8>(order, 0x2F1);
            break;
        }
    }
    return id;
}

s32 GetBreedingOrderAnimalId(void*, s32 which) {
    return PartnerId(which);
}

s32 GetBreedingEventAnimalId(void*, s32 which) {
    return PartnerId(which);
}

bool IsAnimalSaleWindowOpen(void*) {
    u8 beforeEnd;
    u8* save = gSaveGame + 0x10000;
    GameTime* clock = gClock;
    if (Field<GameTime>(save, 0x1B10) <= GameTime(*clock)) {
        {
            GameTime now(*clock);
            beforeEnd = Field<GameTime>(save, 0x1B18) >= now;
        }
        if (beforeEnd && Field<s8>(ActiveOrder(), 0x2DF) != -1) {
            return true;
        }
    }
    return false;
}
}

struct OrderListing {
    u8 prefix[8];
    ObjectBoxStorage* items;
};

extern "C" {
bool HasShippableBoxItems(void*);

void FlagUnshippableItems(void*) {
    OrderListing* first = &Field<OrderListing>(gSaveGame, 0x1119C);
    OrderListing* second = &Field<OrderListing>(gSaveGame, 0x111BC);
    if ((!first->items->Empty() && !HasShippableBoxItems(first)) ||
        (!second->items->Empty() && !HasShippableBoxItems(second))) {
        Field<u32>(gSaveGame, 0x11AFC) |= 0x20;
    }
}

extern const u16 linkNameCharacterCodes[];
extern const u32 lbl_8034BDE8;

u8 EncodeLinkNameCharacter(u16 id) {
    for (u32 i = 0; i < lbl_8034BDE8; ++i) {
        if (id == linkNameCharacterCodes[i]) {
            return i + 1;
        }
    }
    return 0;
}
}
