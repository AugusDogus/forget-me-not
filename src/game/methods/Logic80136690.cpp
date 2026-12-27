#ifdef AWL_HOST
#include "game/OrderList.inl"
#include "game/OrderManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" {
bool ReviewFarmOrders(OrderManager*, OrderList*);
bool StartFacilityUpgrade(UpgradeOrder*, s32);
void QueueFacilityUpgradeEvent(UpgradeOrder*);
void ClearAnimalPurchaseOrder(OrderList*);
void ClearBreedingOrder(OrderList*);
void ClearFacilityUpgradeOrders(OrderList*);

void StageDeferredFarmOrders(OrderManager* self) {
    SaveGame* save = gSaveGame;
    OrderSelection& input = save->orderSelection;
    DailyStatement& order = gRuntimeState->statement;
    order.Clear();
    order.orders.data.purchase = input.data.purchase;
    order.orders.data.service.Copy(input.data.service);
    order.orders.data.flags = input.data.flags;
    ReviewFarmOrders(self, &order.orders);
    const OrderList::Data& data = order.orders.data;
    if (data.purchase != OrderList::NoKind) {
        self->ReassignStall(0x42, 0x44);
        save->eventFlags.story.Set(0x42);
    }
    if (data.service.slot != -1) save->eventFlags.story.Set(0x43);
    for (s32 i = 0; i < 4; ++i) {
        if (data.flags & (1 << i)) {
            StartFacilityUpgrade(&save->upgradeOrder, i);
            QueueFacilityUpgradeEvent(&save->upgradeOrder);
        }
    }
    ClearAnimalPurchaseOrder(&input);
    ClearBreedingOrder(&input);
    ClearFacilityUpgradeOrders(&input);
    self->orders = order;
}
}
#else
#include "game/Barn.h"
#include "game/Field.h"
#include "game/Storage.h"
#include "game/Task.h"

struct OrderHeader {
    virtual ~OrderHeader();
};

struct OrderRecord : virtual OrderHeader {
    virtual ~OrderRecord();
    virtual void Clear();
};

struct OrderDetails : OrderRecord {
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

struct OrderInputBase : virtual OrderDetails {
    virtual ~OrderInputBase();
    virtual void Clear();
};

struct OrderInput : OrderInputBase {
    OrderInput();
    virtual ~OrderInput();
    virtual void Clear();
    u8 reserved[0x18];
};

struct Shipment : virtual OrderHeader {
    Stock stock;
    u8 reserved[0x2C0 - sizeof(Stock)];
    OrderDetails details;
    u32 date;
    s32 payment;
    s32 cost;
    s32 income;

    Shipment();
    virtual ~Shipment();
    virtual void Clear();
};

struct OrderFlagData {
    u8 prefix[0x207C];
    PriorityMask flags;
};

struct OrderManager {
    u8 prefix[0x4C];
    Shipment shipment;
};

extern "C" {
extern u8* gSaveGame;
extern u8* gRuntimeState;
void ClearDailyStatement(Shipment*);
void CopyOrderSelection(OrderInput*, OrderInput*);
void ClearSupplyOrderSlot(OrderDetails*, s32);
void ClearToolOrders(OrderDetails*);
void ClearAnimalSaleOrder(OrderDetails*);
bool ReviewFarmOrders(OrderManager*, OrderDetails*);
void* CopyOrderDetails(OrderDetails*, const OrderDetails&);
void* CopyDailyStatement(Shipment*, Shipment*);
bool StartFacilityUpgrade(void*, s32);
void QueueFacilityUpgradeEvent(void*);
void ClearAnimalPurchaseOrder(OrderDetails&);
void ClearBreedingOrder(OrderDetails&);
void ClearFacilityUpgradeOrders(OrderDetails&);

void StageDeferredFarmOrders(OrderManager* self) {
    Shipment order;
    OrderInput copy;
    u8* save = gSaveGame;
    Shipment* current = &Field<Shipment>(gRuntimeState, 0x6C);
    OrderFlagData* events = &Field<OrderFlagData>(save, 0x10000);
    OrderInput* input = &Field<OrderInput>(save, 0x111DC);
    ClearDailyStatement(&order);
    CopyOrderSelection(&copy, input);
    for (s32 supply = 0; supply < 3; ++supply) {
        ClearSupplyOrderSlot(&copy, supply);
    }
    ClearToolOrders(&copy);
    ClearAnimalSaleOrder(&copy);
    ReviewFarmOrders(self, &copy);
    CopyOrderDetails(&order.details, copy);
    CopyDailyStatement(current, &order);
    if (order.details.kind != 0x1F) {
        Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
        u32 slot = barn.Find(0x42);
        if (slot != 0xFFFFFFFF) {
            barn.Remove(0x42);
            barn.Assign(slot, 0x44);
        }
        events->flags[0x42].Set();
    }
    if (order.details.first != -1) {
        events->flags[0x43].Set();
    }
    s32 upgrade;
    u16 upgrades = order.details.upgrades;
    if (upgrades) {
        for (upgrade = 0; upgrade < 4; ++upgrade) {
            if (upgrades & (1 << upgrade)) {
                StartFacilityUpgrade(save + 0x11A84, upgrade);
                QueueFacilityUpgradeEvent(save + 0x11A84);
            }
        }
    }
    ClearAnimalPurchaseOrder(*input);
    ClearBreedingOrder(*input);
    ClearFacilityUpgradeOrders(*input);
    self->shipment.Clear();
    CopyDailyStatement(&self->shipment, &order);
}
}
#endif
