#ifndef GAME_FARM_ORDERS_H
#define GAME_FARM_ORDERS_H

#include "game/GameTime.h"
#include "game/SaveEntry.h"

struct UpgradeOrder : virtual SaveEntry {
    UpgradeOrder();
    virtual ~UpgradeOrder();
    virtual void Serialize(void*);

    s32 state;
    s16 count;
    bool active;
};

struct AnimalOrders : virtual SaveEntry {
    AnimalOrders();
    virtual ~AnimalOrders();
    virtual void Serialize(void*);

    // This whole block, including name alignment, is transferred together.
    struct Data {
        char name[15];
        s32 id;
        u32 date;
        char firstName[15];
        char secondName[15];
        s32 first;
        s32 second;
        u32 secondDate;
        s16 count;
        u8 kind;
        s32 ids[3];
        u32 lastDate;
        u32 flags;

        void ClearPending();
        void ClearPair();
        void ClearSales();
    } data;
};

struct PendingOrder : virtual SaveEntry {
    PendingOrder();
    virtual ~PendingOrder();
    virtual void Serialize(void*);

    u8 kind;
    struct Details {
        char name[15];
        u8 otherKind;
        s8 first;
        s8 second;
    } details;
    u8 count;
    u8 state;
};

struct OrderSchedule : virtual SaveEntry {
    OrderSchedule();
    virtual ~OrderSchedule();
    virtual void Serialize(void*);

    GameTime saleStart;
    GameTime saleEnd;
    GameTime delivery;
    GameTime settlementStart;
    GameTime settlementEnd;
    GameTime pickupStart;
    GameTime pickupEnd;
    bool reset;
    bool enabled[7];
};

extern "C" {
void ResetPendingAnimalOrder(PendingOrder*);
s32 GetOrderNoticeAnimalId(const AnimalOrders*, s32 index);
AnimalOrders* SetOrderNoticeFlag(AnimalOrders*, s32 index);
void ClearAnimalOrderNotices(AnimalOrders*, s32 animalId);
void SetAnimalSaleWindow(OrderSchedule*, GameTime& start);
void SetAnimalDeliveryTime(OrderSchedule*, const GameTime& time);
void SetShipmentSettlementWindow(OrderSchedule*, GameTime& start);
void SetFarmOrderPickupWindow(OrderSchedule*, GameTime& start);
}

#endif
