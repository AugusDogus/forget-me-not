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
