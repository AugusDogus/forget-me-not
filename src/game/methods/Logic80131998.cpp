#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" s32 CheckAnimalSupplyOrder(s32 index, s32 amount, const Money* account, s32 ignorePrice) {
    const SaveGame* save = gSaveGame;
    const ItemBox& box = save->shelf;
    s32 item = AnimalSupplyId(index);
    if (!save->supplies.Depleted(index)) return 2;
    if (!box.CanChange(item, 1)) return 3;
    if (!box.HasSpace()) return 4;
    u32 total = save->statement.orders.data.supplies[index] + box.Quantity(item);
    if (total >= box.Limit()) return 5;
    if (!ignorePrice && amount * static_cast<u16>(itemTable[item].price) * 10 > account->amount.value) return 6;
    return 0;
}
#else
#include "game/Field.h"
#include "game/Item.h"
#include "game/Singleton.h"
#include "game/Storage.h"
#include "game/Virtual.h"

struct ItemCounts {
    u8 data[0x30];
    s16 counts[3];
};

namespace SupplyOrders {
struct Balance {
    s32 field00;
    s32 money;
};

struct Inventory : VirtualSlots<4, 0x14> {
    virtual bool HasSpace() = 0;
    virtual bool CanAdd(s32 item, s32 amount) = 0;
    virtual void Reserved1C() = 0;
    virtual void Reserved20() = 0;
    virtual s32 Quantity(s32 item) = 0;
    virtual void Reserved28() = 0;
    virtual void Reserved2C() = 0;
    virtual void Reserved30() = 0;
    virtual void Reserved34() = 0;
    virtual void Reserved38() = 0;
    virtual void Reserved3C() = 0;
    virtual u32 Limit() = 0;
};

struct FarmData {
    u8 fields[0x1508];
    ItemCounts orders;
};

struct Save;
extern "C" Save* gSaveGame;

struct Save : Singleton<Save, &gSaveGame> {
    Inventory* Storage() {
        return &Field<Inventory>(this, 0x14D0);
    }

    FarmData* Farm() {
        return &Field<FarmData>(this, 0x10000);
    }

    AnimalSupplies* Supplies() {
        return &Field<AnimalSupplies>(this, 0x118B4);
    }
};

extern "C" {
s16 GetOrderedSupplyQuantity(const ItemCounts*, u16);

s32 CheckAnimalSupplyOrder(s32 index, s32 amount, void* account, s32 ignorePrice) {
    u32 slot = index;
    const Balance* balance = static_cast<const Balance*>(account);
    const AnimalSupplies* supplies = Save::Instance()->Supplies();
    Inventory* inventory = Save::Instance()->Storage();
    const ItemCounts* orders = &Save::Instance()->Farm()->orders;
    s32 item = AnimalSupplyId(slot);

    // The game checks the same supply slot on all three passes.
    for (s32 i = 0; i < 3; ++i) {
        if (!supplies->Depleted(slot)) {
            return 2;
        }
    }
    if (!inventory->CanAdd(item, 1)) {
        return 3;
    }
    if (!inventory->HasSpace()) {
        return 4;
    }
    u32 total = GetOrderedSupplyQuantity(orders, slot) + inventory->Quantity(item);
    if (total >= inventory->Limit()) {
        return 5;
    }
    if (!static_cast<u8>(ignorePrice) &&
        amount * (Field<u16>(&itemTable[item], 0xC) * 10) > balance->money) {
        return 6;
    }
    return 0;
}
}
} // namespace SupplyOrders
#endif
