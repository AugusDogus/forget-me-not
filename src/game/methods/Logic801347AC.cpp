#ifdef AWL_HOST
#include "game/OrderManager.h"
#include "game/SaveGame.h"

extern "C" s32 AdvanceAnimalDeliveryEvents(PendingOrder*);

void OrderManager::DeliverItems(const OrderList& order, bool endOfChapter) {
    SaveGame* save = gSaveGame;
    for (s32 i = 0; i < 3; ++i) {
        s32 quantity = order.data.supplies[i];
        if (quantity <= 0) continue;
        s32 item = AnimalSupplyId(i);
        s32 slot = save->shelf.FindSlot(item);
        if (slot >= 0) {
            s32 total = save->shelf.Quantity(item) + quantity;
            s32 limit = save->shelf.Limit();
            // At a chapter boundary even an exact fill goes to reserve stock.
            if (total > limit || (endOfChapter && total == limit)) {
                save->supplies.Add(i, quantity);
                if (!endOfChapter) flags[4] = true;
                continue;
            }
        }
        save->shelf.Change(item, quantity, -1);
        if (!endOfChapter) flags[0] = true;
    }
    s32 delivered = 0;
    for (s32 i = 0; i < 8; ++i) {
        if (order.data.tools & (1 << i)) {
            s32 item = FarmToolId(i);
            save->toolRack.Register(item);
            save->toolRack.ActivateItem(item);
            if (!endOfChapter && delivered < 3) ids[delivered++] = item;
        }
    }
}

extern "C" bool SettleFarmShipment(OrderManager* self) {
    SaveGame* save = gSaveGame;
    DailyStatement& order = save->statement;
    self->DeliverItems(order.orders, false);
    order.Update();
    if (order.income > 0) {
        LimitedValue<s32>& payment = save->field11A4C.amount;
        payment.Set(payment.value + order.income);
        save->animalOrders.data.flags |= 0x40;
    }
    GameTime time;
    time.ticks = order.ticks;
    save->ledger.SetDate(time.Year(), time.Season(), time.Day());
    save->ledger.RecordDay(&order.stock, &order.orders);
    self->flags[1] = order.stock.HasProducts();
    self->flags[2] = order.stock.HasCrops();
    self->flags[3] = order.orders.data.sale.slot != -1;
    AdvanceAnimalDeliveryEvents(&save->pendingOrder);
    order.Clear();
    return true;
}
#else
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"
#include "game/Storage.h"
#include "game/ToolRack.h"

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

struct OrderPayments {
    u8 prefix[0x1A50];
    OrderBalance payment;
};

struct ShipmentFlags {
    u8 prefix[0x1AFC];
    u32 flags;
};

struct ItemCounts {
    u8 data[0x30];
    s16 counts[3];
};

struct ShipmentData {
    u8 prefix[4];
    Stock stock;
    u8 padding[0x2C4 - 4 - sizeof(Stock)];
    ItemCounts requests;
    u16 tools;
    u8 reserved2FC[0xC];
    u32 date;
    s32 payment;
};

extern "C" {
extern u8* gSaveGame;
s16 GetOrderedSupplyQuantity(const ItemCounts*, u16);
void UpdateDailyStatementTotals(ShipmentData*);
u8* SetLedgerDate(u8*, u32, u32, u32);
void RecordLedgerDay(u8*, Stock*, ItemCounts*);
s32 AdvanceAnimalDeliveryEvents(void*);

bool SettleFarmShipment(PendingOrders* self) {
    u8* save = gSaveGame;
    u8* log = &Field<u8>(save, 0x1578);
    ShipmentData* order = &Field<ShipmentData>(save, 0x11244);
    ObjectBoxStorage* box = &Field<ObjectBoxStorage>(save, 0x14D0);
    AnimalSupplies* supplies = &Field<AnimalSupplies>(save, 0x118B4);
    OrderPayments* money = &Field<OrderPayments>(save, 0x10000);
    ToolRack* tools = &Field<ToolRack>(save, 0x1550);
    ShipmentFlags* sales = &Field<ShipmentFlags>(save, 0x10000);

    s32 id;
    s32 i;
    for (i = 0; i < 3; ++i) {
        s32 quantity = GetOrderedSupplyQuantity(&order->requests, i);
        if (quantity > 0) {
            id = AnimalSupplyId(i);
            s32 slot = box->FindSlot(id);
            if (slot >= 0) {
                s32 item;
                s32 count;
                box->Read(&item, &count, slot);
                if (count + quantity > box->Limit()) {
                    supplies->Add(FindAnimalSupply(id), quantity);
                    self->flags[4] = true;
                    continue;
                }
            }
            box->Change(id, quantity, -1);
            self->flags[0] = true;
        }
    }

    s32 index = 0;
    u16 mask = order->tools;
    for (i = 0; i < 8; ++i) {
        if (mask & (1 << i)) {
            id = FarmToolId(i);
            tools->Register(id);
            tools->ActivateItem(id);
            self->ids[index++] = id;
        }
    }

    UpdateDailyStatementTotals(order);
    if (order->payment > 0) {
        money->payment.Add(order->payment);
        sales->flags |= 0x40;
    }

    GameTime time;
    time.ticks = order->date;
    SetLedgerDate(log, time.Year(), time.Season(), time.Day());
    RecordLedgerDay(log, &order->stock, &order->requests);
    self->flags[1] = order->stock.HasProducts();
    self->flags[2] = order->stock.HasCrops();
    s8 animal = static_cast<s8>(order->requests.data[0x1B]);
    self->flags[3] = animal != -1;
    AdvanceAnimalDeliveryEvents(gSaveGame + 0x11B58);
    Field<Method0<0x318, 0xC, void> >(order, 0).Invoke();
    return true;
}
}
#endif
