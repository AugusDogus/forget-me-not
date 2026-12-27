#ifndef GAME_ORDER_LIST_H
#define GAME_ORDER_LIST_H

#include "dolphin/types.h"
#include "game/SaveEntry.h"

struct OrderName {
    char text[15];
};

struct Sale {
    OrderName name;
    s16 field10;
    u8 kind;
    s8 slot;

    void Copy(const Sale& other) {
        name = other.name;
        field10 = other.field10;
        kind = other.kind;
        slot = other.slot;
    }
};

struct Service {
    OrderName name;
    u8 kind;
    s8 slot;
    s8 partner;

    void Copy(const Service& other) {
        name = other.name;
        kind = other.kind;
        slot = other.slot;
        partner = other.partner;
    }
};

struct OrderList : virtual SaveEntry {
    enum { NoKind = 31 };

    OrderList();
    virtual ~OrderList();
    virtual void Clear();
    virtual void Serialize(void*);

    bool HasPurchase() const;
    bool HasSupplies() const;
    s16 SupplyAmount(s32 slot) const;
    void Copy(const OrderList& other);
    void Merge(OrderList& other);
    bool HasSupply(s32 item) const;
    bool HasTool(s32 item) const;

    struct Data {
        Sale sale;
        Service service;
        u8 purchase;
        s16 supplies[3];
        u16 tools;
        u16 flags;
    } data;
};

struct OrderSelection : virtual OrderList {
    OrderSelection();
    OrderSelection& operator=(const OrderSelection& other);
    virtual ~OrderSelection();
    virtual void Clear();
    virtual void Serialize(void*);

    struct Slot {
        s32 item;
        s16 quantity;
    };

    Slot slots[3];
};

struct BulkOrders : virtual SaveEntry {
    BulkOrders();
    virtual ~BulkOrders();
    virtual void Serialize(void*);

    void Release();
    void Reserve(u16 purchases, u16 services, u16 sales);
    void Add(OrderList& orders);
    void Clear();

    u8* purchases;
    Service* services;
    s16 supplies[3];
    u16 tools;
    u16 flags;
    Sale* sales;
    u16 purchaseCapacity;
    u16 serviceCapacity;
    u16 saleCapacity;
    u16 purchaseCount;
    u16 serviceCount;
    u16 saleCount;
};

extern "C" {
void ClearOrderSelectionSlots(OrderSelection*);
void AllocateBulkOrderStorage(BulkOrders*, u16 purchases, u16 services, u16 sales);
void ResetBulkOrderCounts(BulkOrders*);
void ReleaseBulkOrderStorage(BulkOrders*);
}

#endif
