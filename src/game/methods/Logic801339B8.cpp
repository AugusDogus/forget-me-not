#include "game/Field.h"

#ifdef AWL_HOST
#include "game/OrderList.inl"
#include "game/OrderManager.h"
extern "C" {
bool AreAnimalOrdersClear(void*, bool);

bool AreFarmOrdersClear(void* self) {
    const OrderList& orders = ActiveFarmOrder().orders;
    return AreAnimalOrdersClear(self, false) && !orders.HasSupplies() && !orders.data.tools && !orders.data.flags;
}
}
#else
extern "C" {
extern u8* gSaveGame;
extern void* gOrderManager;
u8* GetActiveFarmOrder(void*);
bool HasOrderNoticeFlag(void*, s32);
bool HasAnimalSupplyOrders(void*);

static inline bool CanOrder() {
    void* orders = gOrderManager;
    u8* pending = GetActiveFarmOrder(gSaveGame + 0x11B58);
    s32 count = 0;
    for (s32 index = 0; index < 4; ++index) {
        if (HasOrderNoticeFlag(orders, index)) {
            count = 1;
            break;
        }
    }
    if (pending[0x2F2] != 0x1F || Field<s8>(pending, 0x2F0) != -1 ||
        Field<s8>(pending, 0x2DF) != -1) {
        ++count;
    }
    return count < 1;
}

bool AreFarmOrdersClear(void*) {
    u8* data = GetActiveFarmOrder(gSaveGame + 0x11B58);
    bool available = CanOrder();
    if (available &&
        (HasAnimalSupplyOrders(data + 0x2C4) || Field<u16>(data, 0x2FA) || Field<u16>(data, 0x2FC))) {
        return false;
    }
    return available;
}
}
#endif
