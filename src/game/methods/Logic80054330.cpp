#include "game/InventorySave.h"
#include "game/Memory.h"
#include "game/OrderList.h"

extern "C" {
void* memset(void*, int, size_t);

s16 GetOrderedSupplyQuantity(const OrderList* self, u16 index) {
    if (index >= 3U) {
        return 0;
    }
    return self->data.supplies[index];
}

s32 GetOrderSelectionItem(const OrderSelection* self, u16 index) {
    return self->slots[index].item;
}

s16 GetOrderSelectionQuantity(const OrderSelection* self, u16 index) {
    return self->slots[index].quantity;
}
}

static inline void ClearSupplies(OrderList& orders) {
    for (s32 i = 0; i < 3; ++i) {
        orders.data.supplies[i] = 0;
    }
}

void OrderSelection::Clear() {
    OrderList& orders = *this;
    orders.data.purchase = NoKind;
    orders.data.service.kind = NoKind;
    memset(orders.data.service.name.text, 0, sizeof(orders.data.service.name.text));
    orders.data.service.slot = -1;
    orders.data.service.partner = -1;
    ClearSupplies(orders);
    orders.data.tools = 0;
    orders.data.flags = 0;
    memset(orders.data.sale.name.text, 0, sizeof(orders.data.sale.name.text));
    orders.data.sale.field10 = 0;
    orders.data.sale.kind = NoKind;
    orders.data.sale.slot = -1;
    ClearOrderSelectionSlots(this);
}

extern "C" s16 GetBulkOrderSupplyQuantity(const BulkOrders* self, u16 index) {
    if (index >= 3) {
        return 0;
    }
    return self->supplies[index];
}

SavedTools::~SavedTools() {}

SavedTools::SavedTools() {
    for (int i = 0; i < 22; ++i) {
        flags[i] = 0;
    }
}
