#include "game/Item.h"
#include "game/OrderList.inl"

inline OrderList::OrderList() {
    Clear();
}

inline OrderList::~OrderList() {}

OrderSelection::OrderSelection() {
#ifdef AWL_HOST
    // The diary keeps the two alignment bytes after each quantity.
    memset(slots, 0, sizeof(slots));
#endif
    ClearOrderSelectionSlots(this);
}

OrderSelection::~OrderSelection() {}

extern "C" bool IsOrderSelectionSlotActive(const OrderSelection* self, u16 index) {
    if (self->slots[index].item != NoItem &&
        (self->HasSupply(self->slots[index].item) || self->HasTool(self->slots[index].item))) {
        return true;
    }
    return false;
}

extern "C" void ClearOrderSelectionSlots(OrderSelection* self) {
    for (s32 i = 0; i < 3; ++i) {
        u16 index = i;
        self->slots[index].item = NoItem;
        self->slots[index].quantity = 0;
    }
}

OrderSelection& OrderSelection::operator=(const OrderSelection& other) {
    data.purchase = other.data.purchase;
    data.service.Copy(other.data.service);
    memcpy(data.supplies, other.data.supplies, sizeof(data.supplies));
    data.tools = other.data.tools;
    data.flags = other.data.flags;
    data.sale.Copy(other.data.sale);
    memcpy(slots, other.slots, sizeof(slots));
    return *this;
}

BulkOrders::~BulkOrders() {
    Release();
}

extern "C" void AllocateBulkOrderStorage(BulkOrders* self, u16 purchases, u16 services, u16 sales) {
    self->Reserve(purchases, services, sales);
}

extern "C" void ResetBulkOrderCounts(BulkOrders* self) {
    self->Clear();
}

extern "C" s16 CountBulkOrderEntries(const BulkOrders* self) {
    s32 i;
    s16 count = 0;
    for (i = 0; i < self->purchaseCount; ++i) {
        if (self->purchases[i] != OrderList::NoKind) {
            ++count;
        }
    }
    for (i = 0; i < self->serviceCount; ++i) {
        if (self->services[i].kind != OrderList::NoKind) {
            ++count;
        }
    }
    for (i = 0; i < 3; ++i) {
        if (self->supplies[i] > 0) {
            ++count;
        }
    }
    for (i = 0; i < 8; ++i) {
        if (self->tools & (1 << i)) {
            ++count;
        }
    }
    for (i = 0; i < 4; ++i) {
        if (self->flags & (1 << i)) {
            ++count;
        }
    }
    for (i = 0; i < self->saleCount; ++i) {
        if (self->sales[i].kind != OrderList::NoKind) {
            ++count;
        }
    }
    return count;
}
