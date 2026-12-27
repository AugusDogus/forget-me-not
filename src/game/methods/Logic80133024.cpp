#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" {
void TryQueueFoodStockRoomDelivery(PendingOrder*);
void TryQueueToolHouseDelivery(PendingOrder*);
void TryQueueDeliveryOutsideOrderRooms(PendingOrder*);

s32 AdvanceAnimalDeliveryEvents(PendingOrder* self) {
    EventBits<16>& flags = gSaveGame->eventFlags.story;
    if (flags.Test(0x36)) {
        flags.Set(0x36, false);
        flags.Set(0x37);
    }
    if (flags.Test(0x38)) {
        flags.Set(0x38, false);
        flags.Set(0x39);
    }
    flags.Set(0x41, false);
    TryQueueFoodStockRoomDelivery(self);
    TryQueueToolHouseDelivery(self);
    TryQueueDeliveryOutsideOrderRooms(self);
    return 0;
}
}
#else
#include "game/Task.h"

struct OrderFlagData {
    u8 prefix[0x207C];
    PriorityMask flags;
};

extern "C" {
extern u8* gSaveGame;
void TryQueueFoodStockRoomDelivery(void*);
void TryQueueToolHouseDelivery(void*);
void TryQueueDeliveryOutsideOrderRooms(void*);

s32 AdvanceAnimalDeliveryEvents(void* self) {
    OrderFlagData* save = reinterpret_cast<OrderFlagData*>(gSaveGame + 0x10000);
    if (save->flags.Get(0x36)) {
        save->flags[0x36].value = 0;
        save->flags[0x37].Set();
    }
    if (save->flags.Get(0x38)) {
        save->flags[0x38].value = 0;
        save->flags[0x39].Set();
    }
    if (save->flags.Get(0x41)) {
        save->flags[0x41].value = 0;
    }
    TryQueueFoodStockRoomDelivery(self);
    TryQueueToolHouseDelivery(self);
    TryQueueDeliveryOutsideOrderRooms(self);
    return 0;
}
}
#endif
