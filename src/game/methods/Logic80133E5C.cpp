#include "game/Task.h"

#include "game/OrderManager.h"

extern "C" void ConstructDailyStatement(void*, s16);
extern "C" void ResetOrderDeliveryState(void*);

OrderManager::OrderManager() : Singleton<OrderManager, &gOrderManager>(this) {
#ifndef AWL_HOST
    ConstructDailyStatement(orders, 1);
#endif
    flags[0] = false;
    flags[1] = false;
    flags[2] = false;
    flags[3] = false;
    flags[4] = false;
    ResetOrderDeliveryState(this);
}
