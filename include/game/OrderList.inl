#include "game/Memory.h"
#include "game/OrderList.h"

extern const s32 AnimalSupplyIds[3];
extern const s32 FarmToolIds[8];

extern "C" {
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);
}

inline bool OrderList::HasSupply(s32 item) const {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyIds[i] && data.supplies[i] > 0) {
            return true;
        }
    }
    return false;
}

inline bool OrderList::HasTool(s32 item) const {
    for (s32 i = 0; i < 8; ++i) {
        if (item == FarmToolIds[i]) {
            return (data.tools & (1 << i)) != 0;
        }
    }
    return false;
}

inline bool OrderList::HasPurchase() const {
    const u8& kind = data.purchase;
    return kind != NoKind;
}

inline bool OrderList::HasSupplies() const {
    for (s32 i = 0; i < 3; ++i) {
        if (data.supplies[i] > 0) {
            return true;
        }
    }
    return false;
}

inline s16 OrderList::SupplyAmount(s32 slot) const { return data.supplies[slot]; }

inline void OrderList::Copy(const OrderList& other) {
    data.sale.Copy(other.data.sale);
    data.service.Copy(other.data.service);
    data.purchase = other.data.purchase;
    memcpy(data.supplies, other.data.supplies, sizeof(data.supplies));
    data.tools = other.data.tools;
    data.flags = other.data.flags;
}

inline void OrderList::Merge(OrderList& other) {
    if (data.purchase == NoKind) {
        data.purchase = other.data.purchase;
    }
    if (data.service.slot == -1) {
        data.service.name = other.data.service.name;
        data.service.kind = other.data.service.kind;
        data.service.slot = other.data.service.slot;
        data.service.partner = other.data.service.partner;
    }
    for (s32 i = 0; i < 3; ++i) {
        data.supplies[i] += other.data.supplies[i];
    }
    if (data.sale.kind == NoKind) {
        data.sale.name = other.data.sale.name;
        data.sale.field10 = other.data.sale.field10;
        data.sale.kind = other.data.sale.kind;
        data.sale.slot = other.data.sale.slot;
    }
    data.tools |= other.data.tools;
    data.flags |= other.data.flags;
}

inline BulkOrders::BulkOrders()
    : purchases(NULL), services(NULL), sales(NULL), purchaseCapacity(0), serviceCapacity(0),
      saleCapacity(0), purchaseCount(0), serviceCount(0), saleCount(0) {
    Clear();
}

inline void BulkOrders::Clear() {
    purchaseCount = 0;
    serviceCount = 0;
    saleCount = 0;
    for (s32 i = 0; i < 3; ++i) {
        supplies[i] = 0;
    }
    tools = 0;
    flags = 0;
}

inline void BulkOrders::Reserve(u16 purchases, u16 services, u16 sales) {
    Release();
    this->purchases = new ("ObjectBoxStorage.cpp", 2287) u8[purchases];
    this->services = new ("ObjectBoxStorage.cpp", 2288) Service[services];
    this->sales = new ("ObjectBoxStorage.cpp", 2289) Sale[sales];
    memset(this->purchases, 0, sizeof(u8) * purchases);
    memset(this->services, 0, sizeof(Service) * services);
    memset(this->sales, 0, sizeof(Sale) * sales);
    for (s32 i = 0; i < purchases; ++i) {
        this->purchases[i] = OrderList::NoKind;
    }
    for (s32 i = 0; i < services; ++i) {
        this->services[i].kind = OrderList::NoKind;
    }
    for (s32 i = 0; i < sales; ++i) {
        this->sales[i].kind = OrderList::NoKind;
    }
    purchaseCapacity = purchases;
    serviceCapacity = services;
    saleCapacity = sales;
    purchaseCount = 0;
    serviceCount = 0;
    saleCount = 0;
}

inline void BulkOrders::Add(OrderList& orders) {
    Sale* sale;
    const Sale* current;
    if (orders.HasPurchase() && purchaseCount < purchaseCapacity) {
        purchases[purchaseCount] = orders.data.purchase;
        ++purchaseCount;
    }
    if (orders.data.service.slot != -1) {
        const Service& entry = orders.data.service;
        if (serviceCount < serviceCapacity) {
            Service& dest = services[serviceCount];
            dest.Copy(entry);
            ++serviceCount;
        }
    }
    if (orders.HasSupplies()) {
        // The original checks the narrowed slot on both the read and the update.
        for (s32 i = 0; i < 3; ++i) {
            s32 amount = static_cast<u16>(i) >= 3U ? 0 : orders.data.supplies[static_cast<u16>(i)];
            if (static_cast<u16>(i) < 3U) {
                supplies[static_cast<u16>(i)] += amount;
            }
        }
    }
    if (orders.data.tools != 0) {
        tools |= orders.data.tools;
    }
    if (orders.data.flags != 0) {
        flags |= orders.data.flags;
    }
    if (orders.data.sale.slot != -1) {
        current = &orders.data.sale;
        if (saleCount < saleCapacity) {
            sale = &sales[saleCount];
            sale->Copy(*current);
            ++saleCount;
        }
    }
}
