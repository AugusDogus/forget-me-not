#ifndef GAME_ORDER_MANAGER_H
#define GAME_ORDER_MANAGER_H

#include "game/Task.h"
#ifdef AWL_HOST
#include "game/Ledger.h"

const DailyStatement& ActiveFarmOrder();
#endif

struct OrderManager;
extern OrderManager* gOrderManager;

struct OrderManager : Task, Singleton<OrderManager, &gOrderManager> {
    OrderManager();
    virtual ~OrderManager();
    virtual s32 BeginUpdate(u32);

#ifdef AWL_HOST
    DailyStatement orders;
    void CollectShipment(DailyStatement& statement);
    void DeliverItems(const OrderList& order, bool endOfChapter);
    bool ReassignStall(s32 reservation, s32 animal);
#else
    u8 orders[0x324];
#endif
    s32 current;
    s32 ids[3];
    bool flags[5];
};

#endif
