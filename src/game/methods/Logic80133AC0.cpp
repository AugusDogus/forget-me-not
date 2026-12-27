#include "game/FarmOrders.h"
#include "game/Field.h"
#include "game/PackedArray.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/OrderManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

const DailyStatement& ActiveFarmOrder() {
    const EventFlags& flags = gSaveGame->eventFlags;
    if (gEventManager->state != 2 && !flags.story.Test(0x37) && !flags.story.Test(0x39)) {
        return gRuntimeState->statement;
    }
    return gSaveGame->activeStatement;
}
#else
struct OrderFlagData {
    u8 prefix[0x207C];
    PackedArray flags;
};

extern "C" {
extern u8* gRuntimeState;
extern void* gEventManager;
extern u8* gSaveGame;

u8* GetActiveFarmOrder(void*) {
    OrderFlagData* save = reinterpret_cast<OrderFlagData*>(gSaveGame + 0x10000);
    if (Field<s32>(gEventManager, 0x4574) != 2 && !save->flags.Get(0x37) && !save->flags.Get(0x39)) {
        return gRuntimeState + 0x6C;
    }
    return gSaveGame + 0x11568;
}
}
#endif

extern "C" void UnsetGameTime(GameTime*);

OrderSchedule::OrderSchedule() {
#ifdef AWL_HOST
    reset = false;
#endif
    enabled[0] = false;
    enabled[1] = false;
    enabled[2] = false;
    enabled[3] = false;
    enabled[4] = false;
    enabled[5] = false;
    enabled[6] = false;
    UnsetGameTime(&pickupStart);
    UnsetGameTime(&pickupEnd);
    UnsetGameTime(&saleStart);
    UnsetGameTime(&saleEnd);
    UnsetGameTime(&delivery);
    UnsetGameTime(&settlementStart);
    UnsetGameTime(&settlementEnd);
}

OrderSchedule::~OrderSchedule() {}
