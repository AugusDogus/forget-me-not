#include <cassert>
#include <cstring>
#include <new>

#include "game/Item.h"
#include "game/OrderList.inl"
#include "save_stream.h"

extern "C" {
void SetOrderSelectionSlot(OrderSelection*, s32, s16, u16);
void ClearOrderSelectionSlot(OrderSelection*, u16);
s32 GetOrderSelectionItem(const OrderSelection*, u16);
s16 GetOrderSelectionQuantity(const OrderSelection*, u16);
bool IsOrderSelectionSlotActive(const OrderSelection*, u16);
s16 GetOrderedSupplyQuantity(const OrderList*, u16);
s16 CountBulkOrderEntries(const BulkOrders*);
s16 GetBulkOrderSupplyQuantity(const BulkOrders*, u16);
}

void* operator new[](size_t size, const char*, long) {
    return ::operator new[](size);
}

static void checkSelection() {
    static_assert(sizeof(OrderList::Data) == 50, "saved farm order size");
    static_assert(sizeof(OrderSelection::Slot) == 8, "saved selection slot size");
    OrderSelection selected;
    for (int i = 0; i < 3; ++i) {
        assert(GetOrderSelectionItem(&selected, i) == NoItem);
        assert(GetOrderSelectionQuantity(&selected, i) == 0);
        assert(!IsOrderSelectionSlotActive(&selected, i));
    }

    SetOrderSelectionSlot(&selected, AnimalSupplyIds[2], 5, 0);
    SetOrderSelectionSlot(&selected, FarmToolIds[6], 1, 2);
    assert(!IsOrderSelectionSlotActive(&selected, 0));
    assert(!IsOrderSelectionSlotActive(&selected, 2));
    selected.data.supplies[2] = 5;
    selected.data.tools = 1 << 6;
    selected.data.service.slot = 2;
    selected.data.service.partner = 3;
    selected.data.service.kind = 1;
    selected.data.sale.slot = 7;
    selected.data.sale.kind = 24;
    assert(IsOrderSelectionSlotActive(&selected, 0) && IsOrderSelectionSlotActive(&selected, 2));
    assert(GetOrderedSupplyQuantity(&selected, 2) == 5 && GetOrderedSupplyQuantity(&selected, 3) == 0);

    OrderSelection copy;
    copy = selected;
    ClearOrderSelectionSlot(&selected, 0);
    assert(!IsOrderSelectionSlotActive(&selected, 0) && IsOrderSelectionSlotActive(&copy, 0));
    assert(GetOrderSelectionQuantity(&copy, 0) == 5);
    assert(GetOrderSelectionItem(&copy, 2) == FarmToolIds[6]);

    SaveBuffer<74> stream;
    copy.Serialize(&stream);
    assert(stream.calls == 2 && stream.cursor == sizeof(stream.bytes));
    assert(std::memcmp(stream.bytes, copy.slots, sizeof(copy.slots)) == 0);
    assert(std::memcmp(stream.bytes + sizeof(copy.slots), &copy.data, sizeof(copy.data)) == 0);
    copy.Clear();
    assert(copy.data.purchase == OrderList::NoKind && copy.data.sale.kind == OrderList::NoKind);
    assert(copy.data.sale.slot == -1 && copy.data.service.slot == -1 && copy.data.service.partner == -1);
    assert(copy.data.tools == 0 && copy.data.supplies[2] == 0 && copy.slots[2].item == NoItem);
    stream.Rewind();
    copy.Serialize(&stream);
    assert(IsOrderSelectionSlotActive(&copy, 0) && IsOrderSelectionSlotActive(&copy, 2));
    assert(copy.data.sale.slot == 7 && copy.data.service.partner == 3);
}

static void checkAggregation() {
    OrderList day;
    day.data.purchase = 24;
    day.data.service.slot = 3;
    day.data.service.kind = 1;
    day.data.sale.slot = 4;
    day.data.sale.kind = 25;
    day.data.supplies[1] = 2;
    day.data.tools = 2;
    day.data.flags = 1;
    BulkOrders combined;
    combined.Reserve(1, 1, 2);
    combined.Add(day);
    day.data.purchase = 26;
    day.data.service.slot = 1;
    day.data.sale.slot = 2;
    day.data.supplies[1] = 5;
    day.data.tools = 4;
    combined.Add(day);
    assert(combined.purchaseCount == 1 && combined.purchases[0] == 24);
    assert(combined.serviceCount == 1 && combined.services[0].slot == 3);
    assert(combined.saleCount == 2 && combined.sales[0].slot == 4 && combined.sales[1].slot == 2);
    assert(combined.supplies[1] == 7 && combined.tools == 6 && combined.flags == 1);
}

static void checkBulkSave() {
    static_assert(sizeof(Service) == 18 && sizeof(Sale) == 20, "saved order record sizes");
    BulkOrders orders;
    assert(!orders.purchases && !orders.services && !orders.sales);
    AllocateBulkOrderStorage(&orders, 3, 2, 1);
    assert(CountBulkOrderEntries(&orders) == 0);
    assert(orders.purchases[2] == OrderList::NoKind);
    assert(orders.services[1].kind == OrderList::NoKind);
    assert(orders.sales[0].kind == OrderList::NoKind);

    orders.purchaseCount = 2;
    orders.purchases[0] = 24;
    orders.serviceCount = 1;
    orders.services[0].kind = 10;
    orders.services[0].slot = 4;
    orders.services[0].partner = -1;
    std::strcpy(orders.services[0].name.text, "Clover");
    orders.saleCount = 1;
    orders.sales[0].kind = 25;
    orders.sales[0].slot = 6;
    orders.supplies[0] = 2;
    orders.supplies[2] = 3;
    orders.tools = 0x82;
    orders.flags = 8;
    // A sentinel inside the active range and an unused slot outside it both stay uncounted.
    orders.purchases[2] = 11;
    assert(CountBulkOrderEntries(&orders) == 8);

    // The save stores full capacities before the arrays, then the three active counts.
    SaveBuffer<81> stream;
    orders.Serialize(&stream);
    assert(stream.calls == 12 && stream.cursor == sizeof(stream.bytes));
    assert(stream.bytes[6] == 24 && stream.bytes[7] == OrderList::NoKind && stream.bytes[8] == 11);

    BulkOrders restored;
    AllocateBulkOrderStorage(&restored, 1, 1, 2);
    stream.Rewind();
    restored.Serialize(&stream);
    assert(stream.calls == 12 && stream.cursor == sizeof(stream.bytes));
    assert(restored.purchaseCapacity == 3 && restored.serviceCapacity == 2 && restored.saleCapacity == 1);
    assert(restored.purchaseCount == 2 && restored.serviceCount == 1 && restored.saleCount == 1);
    assert(restored.purchases[2] == 11);
    assert(std::strcmp(restored.services[0].name.text, "Clover") == 0);
    assert(restored.services[0].slot == 4 && restored.services[0].partner == -1);
    assert(restored.sales[0].slot == 6 && restored.sales[0].kind == 25);
    assert(GetBulkOrderSupplyQuantity(&restored, 2) == 3 && GetBulkOrderSupplyQuantity(&restored, 3) == 0);
    assert(restored.tools == 0x82 && restored.flags == 8 && CountBulkOrderEntries(&restored) == 8);

    ResetBulkOrderCounts(&restored);
    assert(restored.purchaseCapacity == 3 && restored.services && restored.sales);
    assert(CountBulkOrderEntries(&restored) == 0);
    ReleaseBulkOrderStorage(&restored);
    assert(!restored.purchases && !restored.services && !restored.sales);
    assert(restored.purchaseCapacity == 0 && restored.serviceCapacity == 0 && restored.saleCapacity == 0);
}

int main() {
    checkSelection();
    checkAggregation();
    checkBulkSave();
}
