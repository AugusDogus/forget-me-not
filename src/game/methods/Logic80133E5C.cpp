#include "game/Task.h"

struct OrderManager;
extern OrderManager* gOrderManager;

struct OrderManager : Task, Singleton<OrderManager, &gOrderManager> {
    OrderManager();
    virtual ~OrderManager();
    virtual s32 BeginUpdate(u32);

    u8 orders[0x324];
    s32 current;
    s32 ids[3];
    bool flags[5];
};

extern "C" void ConstructDailyStatement(void*, s16);
extern "C" void ResetOrderDeliveryState(void*);

OrderManager::OrderManager() : Singleton<OrderManager, &gOrderManager>(this) {
    ConstructDailyStatement(orders, 1);
    flags[0] = false;
    flags[1] = false;
    flags[2] = false;
    flags[3] = false;
    flags[4] = false;
    ResetOrderDeliveryState(this);
}
