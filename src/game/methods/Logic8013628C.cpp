#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/OrderList.inl"
#include "game/OrderManager.h"
#include "game/SaveGame.h"

extern "C" void SendAnimalSaleEvent(void*, s32);

extern "C" void SettleChapterFarmOrders(OrderManager* self) {
    SaveGame* save = gSaveGame;
    DailyStatement order;
    self->CollectShipment(order);
    self->DeliverItems(order.orders, true);
    save->orderSelection.Clear();
    SendAnimalSaleEvent(self, order.orders.data.sale.slot);
    order.stock.Add(self->orders.stock);
    order.orders.Merge(self->orders.orders);
    order.Update();
    if (order.income > 0) {
        save->money.amount.Set(save->money.amount.value + order.income);
    }
    save->ledger.ClearDays();
    save->ledger.SetDate(gClock->Year() + 1, 0, 0);
    save->ledger.RecordDay(&order.stock, &order.orders);
}
#else
#include "game/AnimalEvent.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/ObjectBoxStorage.h"
#include "game/ToolRack.h"
#include "game/Field.h"
#include "game/Storage.h"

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

struct OrderManager {
    u8 prefix[0x4C];
    Shipment shipment;
};

namespace {
struct OrderBalance {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
};
} // namespace

struct SaleRecord {
    u8 prefix[8];
    Method0<4, 0x10, bool>* items;
};

struct SaleFlags {
    u8 prefix[0x60];
    u32 flags;
};

extern "C" {
extern void* gAnimalActors;
extern u8* gSaveGame;
s32 FindCalfId(void*);
s32 GetActorIdForAnimal(void*, s32);

static inline void SellAnimal(OrderManager*, s32 id) {
    if (id != -1) {
        if (id == FindCalfId(gSaveGame + 0x27E60)) {
            gSaveGame[0x299AF] = 0;
            gSaveGame[0x299B0] = 0;
        }
        AnimalEvent event(0x7B5, 0x28, NULL, GetActorIdForAnimal(gAnimalActors, id), 0, origin, 0.0f);
        SendActorMessage(&event);
    }
}

void ClearDailyStatement(Shipment*);
bool ReviewFarmOrders(OrderManager*, OrderDetails*);
void* CopyOrderDetails(OrderDetails*, const OrderDetails&);

void TransferBoxItemsToStock(SaleRecord*, Stock*);
bool HasAnimalSupplyOrders(OrderDetails*);
s16 GetOrderedSupplyQuantity(const OrderDetails*, u16);
void AddShipmentStock(Stock*, Stock*);
void MergeFarmOrders(OrderDetails*, OrderDetails*);
void UpdateDailyStatementTotals(Shipment*);
void ClearLedgerDays(void*);
u8* SetLedgerDate(void*, u32, u32, u32);
void RecordLedgerDay(void*, Stock*, OrderDetails*);

static inline s32 OrderedTool(s32 i) {
    return FarmToolId(i);
}

static inline void InstallOrderedTools(const u32& mask, ToolRack* tools) {
    if (mask) {
        for (s32 tool = 0; tool < 8; ++tool) {
            if (mask & (1 << tool)) {
                s32 toolId = OrderedTool(tool);
                tools->Register(toolId);
                tools->ActivateItem(toolId);
            }
        }
    }
}

void SettleChapterFarmOrders(OrderManager* self) {
    s32 supplyId;
    Shipment order;
    u8* save = gSaveGame;
    SaleRecord* first = &Field<SaleRecord>(save, 0x1119C);
    SaleRecord* second = &Field<SaleRecord>(save, 0x111BC);
    OrderInput* input = &Field<OrderInput>(save, 0x111DC);
    ObjectBoxStorage* box = &Field<ObjectBoxStorage>(save, 0x14D0);
    ToolRack* tools = &Field<ToolRack>(save, 0x1550);
    AnimalSupplies* supplies = &Field<AnimalSupplies>(save, 0x118B4);
    SaleFlags* sales = &Field<SaleFlags>(save, 0x11A9C);

    ClearDailyStatement(&order);
    TransferBoxItemsToStock(first, &order.stock);
    TransferBoxItemsToStock(second, &order.stock);
    if (!first->items->Invoke() || !second->items->Invoke()) {
        sales->flags |= 0x20;
    }
    ReviewFarmOrders(self, input);
    CopyOrderDetails(&order.details, *input);
    if (HasAnimalSupplyOrders(&order.details)) {
        for (s32 supply = 0; supply < 3; ++supply) {
            s32 quantity = GetOrderedSupplyQuantity(&order.details, supply);
            if (quantity > 0) {
                supplyId = AnimalSupplyId(supply);
                s32 slot = box->FindSlot(supplyId);
                if (slot >= 0) {
                    s32 item;
                    s32 count;
                    box->Read(&item, &count, slot);
                    if (count + quantity >= box->Limit()) {
                        supplies->Add(FindAnimalSupply(supplyId), quantity);
                        continue;
                    }
                }
                box->Change(supplyId, quantity, -1);
            }
        }
    }

    InstallOrderedTools(order.details.tools, tools);
    input->Clear();
    if (order.details.saleId != -1) {
        s32 id = order.details.saleId;
        SellAnimal(self, id);
    }
    AddShipmentStock(&order.stock, &self->shipment.stock);
    MergeFarmOrders(&order.details, &self->shipment.details);
    UpdateDailyStatementTotals(&order);
    if (order.payment > 0) {
        Field<OrderBalance>(save, 0x11A18).Add(order.payment);
    }

    GameTime time;
    u8* log = &Field<u8>(save, 0x1578);
    ClearLedgerDays(log);
    time.ticks = gClock->ticks;
    SetLedgerDate(log, time.Year() + 1, 0, 0);
    RecordLedgerDay(log, &order.stock, &order.details);
}
}
#endif
