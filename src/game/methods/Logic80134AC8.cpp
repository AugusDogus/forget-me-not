#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/OrderManager.h"
#include "game/SaveGame.h"

extern "C" {
void RemoveFarmToolOrder(OrderList*, s32);
void RemoveAnimalSupplyOrder(OrderList*, s32);
OrderList* RemoveFacilityUpgradeOrder(OrderList*, s32);
void ClearAnimalPurchaseOrder(OrderList*);
void ClearBreedingOrder(OrderList*);
void ClearAnimalSaleOrder(OrderList*);
s32 ResolveSavedNameIndex(s32);
s32 GetAnimalPurchasePrice(s32);
s32 GetBreedingOrderPrice(u32);
s32 GetFacilityPurchasePrice(s32);
s32 CheckAnimalPurchaseOrder(const OrderList*, const Money*, u8);
s32 CheckCowBreedingOrder(const OrderList*, const Money*, u8);
s32 CheckBreedingPartner(const OrderList*, u8);
s32 CheckAnimalSupplyOrder(s32, s32, const Money*, s32);
s32 CheckFarmToolOrder(s32, const Money*, u8);
s32 CheckFacilityPurchaseOrder(s32, const Money*, s32*, u8);
s32 CheckAnimalSaleOrder(const OrderList*);
s32 RecordAnimalSaleNotice(AnimalOrders*, const char*, s32, const u32*, s32);
u32 RecordBreedingNotice(AnimalOrders*, const char*, const u8*, s32, s32, const u32*, s16, u8, u32);
void RecordSupplyOrderNotice(AnimalOrders*, s32, const u32*, s32, u32);

static void RefundFarmOrder(s32 amount) {
    LimitedValue<s32>& balance = gSaveGame->field11A30.amount;
    balance.Set(balance.value + amount);
}

static void ReviewBreedingOrder(OrderList* order) {
    const Service& service = order->data.service;
    if (service.slot == -1) return;
    s32 status = CheckCowBreedingOrder(order, &gSaveGame->money, true);
    bool primary = true;
    if (!status && service.partner != -1) {
        status = CheckBreedingPartner(order, true);
        primary = false;
    }
    if (!status) return;
    AnimalOrders* notices = &gSaveGame->animalOrders;
    s32 price = GetBreedingOrderPrice(service.kind);
    if (status == 1 || status == 11) {
        SetOrderNoticeFlag(notices, 7);
    } else if (status == 5 || status == 6 || status == 9) {
        const u8* other = service.partner == -1 ? NULL :
            GetSavedName(&gSaveGame->names, ResolveSavedNameIndex(service.partner));
        RecordBreedingNotice(notices, service.name.text, other, service.slot, service.partner,
                             &gClock->ticks, price, primary, status == 5 ? 2 : 3);
    }
    RefundFarmOrder(price);
    ClearBreedingOrder(order);
}

bool ReviewFarmOrders(OrderManager*, OrderList* order) {
    Money* account = &gSaveGame->money;
    AnimalOrders* notices = &gSaveGame->animalOrders;
    const OrderList::Data& data = order->data;
    if (data.purchase != OrderList::NoKind && CheckAnimalPurchaseOrder(order, account, true)) {
        SetOrderNoticeFlag(notices, 7);
        RefundFarmOrder(GetAnimalPurchasePrice(data.purchase));
        ClearAnimalPurchaseOrder(order);
    }
    ReviewBreedingOrder(order);
    for (s32 i = 0; i < 3; ++i) {
        s32 quantity = data.supplies[i];
        if (quantity <= 0) continue;
        s32 status = CheckAnimalSupplyOrder(i, quantity, account, true);
        if (!status) continue;
        s32 item = AnimalSupplyId(i);
        if (status == 3 || status == 4) RecordSupplyOrderNotice(notices, item, &gClock->ticks, i, 4);
        RefundFarmOrder(static_cast<u16>(itemTable[item].price) * 10 * quantity);
        RemoveAnimalSupplyOrder(order, item);
    }
    for (s32 i = 0; i < 8; ++i) {
        if ((data.tools & (1 << i)) && CheckFarmToolOrder(i, account, true)) {
            s32 item = FarmToolId(i);
            RefundFarmOrder(static_cast<u16>(itemTable[item].price) * 10);
            RemoveFarmToolOrder(order, item);
        }
    }
    for (s32 i = 0; i < 4; ++i) {
        s32 unavailable;
        if ((data.flags & (1 << i)) && CheckFacilityPurchaseOrder(i, account, &unavailable, true)) {
            RefundFarmOrder(GetFacilityPurchasePrice(i));
            RemoveFacilityUpgradeOrder(order, i);
        }
    }
    if (data.sale.slot != -1) {
        s32 status = CheckAnimalSaleOrder(order);
        if (status >= 2 && status <= 4) {
            RecordAnimalSaleNotice(notices, data.sale.name.text, data.sale.slot, &gClock->ticks, status != 2);
        }
        if (status) ClearAnimalSaleOrder(order);
    }
    return true;
}
}
#else
#include "game/Barn.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Storage.h"

namespace {
struct OrderBalance {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(s32 amount) {
        if (amount < 0) {
            s32 lower = minimum;
            if (lower - amount <= value) {
                value += amount;
            } else {
                value = lower;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
};

struct PurchaseSave {
    u8 prefix[0x11A14];
    u8 account[0x20];
    OrderBalance balance;
    u8 reserved[0x11A9C - 0x11A40];
    u8 events[0x11D00 - 0x11A9C];
    u8 names[8 + 0x3A * 15];
};

struct PurchaseRequest {
    u8 prefix[8];
    char name[15];
    u8 reserved17[4];
    s8 saleId;
    char firstName[15];
    u8 breed;
    s8 first;
    s8 second;
    u8 kind;
    u8 reserved2F;
    s16 quantities[3];
    u16 tools;
    u16 upgrades;
};

struct PurchaseReview {
    s32 primary;
    PurchaseSave* save;
};
} // namespace

extern "C" {
extern u8* gSaveGame;
void RemoveFarmToolOrder(void*, s32);
void RemoveAnimalSupplyOrder(void*, s32);
void RemoveFacilityUpgradeOrder(void*, s32);
s16 GetOrderedSupplyQuantity(const void*, u16);
void ClearAnimalPurchaseOrder(void*);
s32 ClearBreedingOrder(void*);
void ClearAnimalSaleOrder(void*);
const char* GetSavedName(const void*, s32);
s32 ResolveSavedNameIndex(s32);
s32 GetAnimalPurchasePrice(s32);
s32 GetBreedingOrderPrice(u32);
s32 GetFacilityPurchasePrice(s32);
u8 IsLivestockOrderKind(s32);
s32 CheckAnimalPurchaseOrder(PurchaseRequest*, void*, u8);
s32 CheckCowBreedingOrder(const PurchaseRequest*, const void*, u8);
s32 CheckBreedingPartner(const PurchaseRequest*, u8);
s32 CheckAnimalSupplyOrder(s32, s32, void*, s32);
s32 CheckFarmToolOrder(s32, const void*, u8);
s32 CheckFacilityPurchaseOrder(s32, void*, s32*, u8);
s32 CheckAnimalSaleOrder(const void*, bool);
void* SetOrderNoticeFlag(void*, s32);
s32 RecordAnimalSaleNotice(void*, const char*, s32, const u32*, s32);
u32 RecordBreedingNotice(void*, const char*, const char*, s32, s32, const u32*, s32, s32, u32);
void RecordSupplyOrderNotice(void*, s32, const u32*, s32, u32);

// The order review is inlined into the manager callback.
#pragma inline_max_size(1500)

static inline bool ReviewPurchases(PurchaseRequest* order) {
    PurchaseReview context;
    GameClock* clock;
    u8* events;
    u8* account;
    s32 supply;
    const char* firstName;
    s32 supplyStatus;
    s32 second;
    s32 first;
    s32 upgrade;
    s32 supplyId;
    s32 tool;
    s32 price;
    s32 serviceStatus;
    s32 upgrades;
    const char* secondName;
    s32 tools;
    const u8* names;

    context.save = &Field<PurchaseSave>(gSaveGame, 0);
    account = context.save->account;
    names = context.save->names;
    events = context.save->events;
    clock = gClock;

    if (order->kind != 0x1F && CheckAnimalPurchaseOrder(order, account, true) != 0) {
        SetOrderNoticeFlag(events, 7);
        s32 cost = GetAnimalPurchasePrice(order->kind);
        OrderBalance& balance = context.save->balance;
        balance.Add(cost);
        ClearAnimalPurchaseOrder(order);
        if (IsLivestockOrderKind(order->kind)) {
            Field<Barn>(gSaveGame, 0x123D0).Remove(0x42);
        }
    }

    if (order->first != -1) {
        serviceStatus = CheckCowBreedingOrder(order, account, true);
        context.primary = 1;
        if (!serviceStatus && order->second != -1) {
            serviceStatus = CheckBreedingPartner(order, true);
            context.primary = 0;
        }
        if (serviceStatus) {
            firstName = order->firstName;
            first = order->first;
            second = Field<s8>(order, 0x2D);
            if (order->second != -1) {
                secondName = GetSavedName(names, ResolveSavedNameIndex(second));
            } else {
                secondName = NULL;
            }
            price = GetBreedingOrderPrice(order->breed);
            switch (serviceStatus) {
            case 1:
            case 11:
                SetOrderNoticeFlag(events, 7);
                break;
            case 5:
                RecordBreedingNotice(events, firstName, secondName, first, second, &clock->ticks, price,
                            context.primary, 2);
                break;
            case 6:
            case 9:
                RecordBreedingNotice(events, firstName, secondName, first, second, &clock->ticks, price,
                            context.primary, 3);
                break;
            }
            OrderBalance& balance = context.save->balance;
            balance.Add(price);
            ClearBreedingOrder(order);
        }
    }

    for (supply = 0; supply < 3; ++supply) {
        s32 count = GetOrderedSupplyQuantity(order, supply);
        if (count > 0) {
            supplyStatus = CheckAnimalSupplyOrder(supply, count, account, true);
            if (supplyStatus) {
                supplyId = AnimalSupplyId(supply);
                switch (supplyStatus) {
                case 3:
                case 4:
                    RecordSupplyOrderNotice(events, supplyId, &clock->ticks, supply, 4);
                    break;
                }
                s32 supplyPrice = Field<u16>(&itemTable[supplyId], 0xC) * 10;
                s32 quantity = GetOrderedSupplyQuantity(order, supply);
                OrderBalance& balance = context.save->balance;
                balance.Add(supplyPrice * quantity);
                RemoveAnimalSupplyOrder(order, supplyId);
            }
        }
    }

    tool = 0;
    tools = order->tools;
    for (; tool < 8; ++tool) {
        if ((tools & (1 << tool)) && CheckFarmToolOrder(tool, account, true)) {
            context.save->balance.Add(Field<u16>(&itemTable[FarmToolId(tool)], 0xC) * 10);
            RemoveFarmToolOrder(order, FarmToolId(tool));
        }
    }

    upgrade = 0;
    upgrades = order->upgrades;
    for (; upgrade < 4; ++upgrade) {
        s32 index;
        if ((upgrades & (1 << upgrade)) && CheckFacilityPurchaseOrder(upgrade, account, &index, true)) {
            s32 cost = GetFacilityPurchasePrice(upgrade);
            OrderBalance& balance = context.save->balance;
            balance.Add(cost);
            RemoveFacilityUpgradeOrder(order, upgrade);
        }
    }

    if (order->saleId != -1) {
        s32 saleStatus = CheckAnimalSaleOrder(order, true);
        if (saleStatus) {
            switch (saleStatus) {
            case 2:
                RecordAnimalSaleNotice(events, order->name, order->saleId, &clock->ticks, 0);
                break;
            case 3:
            case 4:
                RecordAnimalSaleNotice(events, order->name, order->saleId, &clock->ticks, 1);
                break;
            }
            ClearAnimalSaleOrder(order);
        }
    }

    return true;
}

bool ReviewFarmOrders(void*, PurchaseRequest* order) {
    return ReviewPurchases(order);
}
}
#endif
