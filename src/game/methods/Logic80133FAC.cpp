#include "game/Task.h"
#include "game/Field.h"
#include "game/Virtual.h"
#include "game/FrameEvents.h"
#include "game/Storage.h"

#include "game/OrderManager.h"

extern "C" void DestroyDailyStatement(void*, s16);

OrderManager::~OrderManager() {
#ifndef AWL_HOST
    DestroyDailyStatement(orders, -1);
#endif
}

#ifdef AWL_HOST
#include "game/OrderList.inl"
#include "game/SaveGame.h"

extern "C" {
void ResetOrderDeliveryState(OrderManager*);
void TransferBoxItemsToStock(BoxOwner*, ReportStock*);
bool ReviewFarmOrders(OrderManager*, OrderList*);
bool StartFacilityUpgrade(UpgradeOrder*, s32);

bool ResetPendingFarmOrders(OrderManager* self) {
    ResetOrderDeliveryState(self);
    gSaveGame->activeStatement.Clear();
    ResetPendingAnimalOrder(&gSaveGame->pendingOrder);
    return true;
}
}

void OrderManager::CollectShipment(DailyStatement& statement) {
    SaveGame* save = gSaveGame;
    statement.Clear();
    TransferBoxItemsToStock(&save->productStorage, &statement.stock);
    TransferBoxItemsToStock(&save->cropStorage, &statement.stock);
    if (!save->productStorage.box->Empty() || !save->cropStorage.box->Empty()) {
        save->animalOrders.data.flags |= 0x20;
    }
    ReviewFarmOrders(this, &save->orderSelection);
    statement.orders.Copy(save->orderSelection);
}

extern "C" bool PrepareFarmShipment(OrderManager* self) {
    SaveGame* save = gSaveGame;
    self->CollectShipment(save->statement);
    save->activeStatement = save->statement;
    for (s32 i = 0; i < 4; ++i) {
        if (save->orderSelection.data.flags & (1 << i)) {
            StartFacilityUpgrade(&save->upgradeOrder, i);
        }
    }
    save->statement.ticks = gClock->ticks;
    save->orderSelection.Clear();
    return true;
}
#else
struct PendingOrders {
    u8 prefix[0x370];
    s32 current;
    s32 ids[3];
    bool flags[5];

    void Reset() {
        for (int i = 0; i < 3; ++i) {
            ids[i] = 0;
        }
        current = -1;
        flags[0] = false;
        flags[1] = false;
        flags[2] = false;
        flags[3] = false;
        flags[4] = false;
    }
};

struct OrderRecord {
    u8 prefix[0x1B60];
    u8 kind;
    char name[15];
    u8 otherKind;
    s8 first;
    s8 second;
    u8 count;
    u8 state;
};

extern "C" {
extern u8* gSaveGame;
void* memset(void*, int, unsigned long);

bool ResetPendingFarmOrders(PendingOrders* self) {
    self->Reset();
    Field<Method0<0x318, 0xC, void> >(gSaveGame, 0x11568).Invoke();
    OrderRecord* save = reinterpret_cast<OrderRecord*>(gSaveGame + 0x10000);
    save->kind = 0x1F;
    save->otherKind = 0x1F;
    memset(save->name, 0, sizeof(save->name));
    save->first = -1;
    save->second = -1;
    save->count = 0;
    save->state = 0;
    return true;
}
}
struct OrderDetails {
    u8 prefix[0x38];
    u16 upgrades;
};

struct OrderInput : virtual OrderDetails {
    virtual ~OrderInput();
    virtual void Clear();
};

struct SaleRecord {
    u8 prefix[8];
    Method0<4, 0x10, bool>* items;
};

struct Shipment {
    u8 prefix[4];
    Stock stock;
};

struct SaleFlags {
    u8 prefix[0x1AFC];
    u32 flags;
};

extern "C" {
void TransferBoxItemsToStock(SaleRecord*, Stock*);
bool ReviewFarmOrders(void*, OrderDetails*);
void* CopyOrderDetails(void*, const OrderDetails&);
void* CopyDailyStatement(void*, void*);
bool StartFacilityUpgrade(void*, s32);

bool PrepareFarmShipment(void* self) {
    u8* save = gSaveGame;
    SaleRecord* first = &Field<SaleRecord>(save, 0x1119C);
    SaleRecord* second = &Field<SaleRecord>(save, 0x111BC);
    OrderInput* input = &Field<OrderInput>(save, 0x111DC);
    Shipment* order = &Field<Shipment>(save, 0x11244);
    u8* target = &Field<u8>(save, 0x11568);
    SaleFlags* sales = &Field<SaleFlags>(save, 0x10000);
    Field<Method0<0x318, 0xC, void> >(order, 0).Invoke();
    TransferBoxItemsToStock(first, &order->stock);
    TransferBoxItemsToStock(second, &order->stock);
    if (!first->items->Invoke() || !second->items->Invoke()) {
        sales->flags |= 0x20;
    }
    ReviewFarmOrders(self, input);
    CopyOrderDetails(&Field<u8>(order, 0x2C4), *input);
    CopyDailyStatement(target, order);
    u16 upgrades = input->upgrades;
    if (upgrades) {
        for (s32 i = 0; i < 4; ++i) {
            if (upgrades & (1 << i)) {
                StartFacilityUpgrade(save + 0x11A84, i);
            }
        }
    }
    Field<u32>(order, 0x308) = gClock->ticks;
    input->Clear();
    return true;
}
}
#endif
