#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/OrderManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" {
bool AreFarmOrdersClear(void*);
bool HasShipmentStock(void*);
bool HasPendingAnimalSale(void*);
bool MatchesDeliverySchedule(PendingOrder*, s32);

bool AreAnimalOrdersClear(void*, bool ignoreKind) {
    const OrderList::Data& orders = ActiveFarmOrder().orders.data;
    return !(gSaveGame->animalOrders.data.flags & 0xF) &&
           (ignoreKind || orders.purchase == OrderList::NoKind) &&
           orders.service.slot == -1 && orders.sale.slot == -1;
}

void TryQueueFarmOrderPickup(PendingOrder* self) {
    const OrderSchedule& schedule = gSaveGame->orderSchedule;
    if (schedule.pickupStart <= *gClock && schedule.pickupEnd >= *gClock &&
        gSaveGame->rooms[7] == 10 && !AreFarmOrdersClear(self)) {
        gSaveGame->eventFlags.story.Set(0x3A);
    }
}

void TryQueueAnimalOrderEvent(PendingOrder* self) {
    const OrderSchedule& schedule = gSaveGame->orderSchedule;
    if (schedule.pickupStart <= *gClock && schedule.pickupEnd >= *gClock &&
        gSaveGame->rooms[0] != 10 && !AreAnimalOrdersClear(self, true) && !gRuntimeState->field3F0) {
        gSaveGame->eventFlags.story.Set(0x3B);
        self->state = 1;
    }
}

void TryQueueShipmentSettlement(PendingOrder* self) {
    const OrderSchedule& schedule = gSaveGame->orderSchedule;
    if (schedule.settlementStart <= *gClock && schedule.settlementEnd >= *gClock &&
        gSaveGame->rooms[7] == 10 && (HasShipmentStock(gOrderManager) || HasPendingAnimalSale(gOrderManager)) &&
        (MatchesDeliverySchedule(self, 2) || MatchesDeliverySchedule(self, 3) ||
         MatchesDeliverySchedule(self, 5) || MatchesDeliverySchedule(self, 6))) {
        gSaveGame->eventFlags.story.Set(0x3C);
    }
}
}
#else
struct OrderTimeData {
    u8 prefix[0x1B38];
    GameTime begin;
    GameTime end;
    u8 reserved[0x207C - 0x1B48];
    PriorityMask flags;
};

extern "C" {
extern u8* gSaveGame;
bool AreFarmOrdersClear(void*);

void TryQueueFarmOrderPickup(void* self) {
    OrderTimeData& data = Field<OrderTimeData>(gSaveGame, 0x10000);
    u8* save = gSaveGame;
    GameClock* clock = gClock;
    if (data.begin <= GameTime(*clock) && data.end >= GameTime(*clock) &&
        Field<s32>(save, 0x2A2AC) == 10 && !AreFarmOrdersClear(self)) {
        Field<OrderTimeData>(save, 0x10000).flags[0x3A].Set();
    }
}

extern void* gRuntimeState;
bool AreAnimalOrdersClear(void*, bool);

void TryQueueAnimalOrderEvent(void* self) {
    u8* save = gSaveGame;
    u8* state = &Field<u8>(gRuntimeState, 0);
    OrderTimeData& data = Field<OrderTimeData>(gSaveGame, 0x10000);
    GameClock* clock = gClock;
    if (data.begin <= GameTime(*clock) && data.end >= GameTime(*clock) &&
        Field<s32>(save, 0x2A290) != 10 && !AreAnimalOrdersClear(self, true) && !Field<bool>(state, 0x3F0)) {
        Field<OrderTimeData>(save, 0x10000).flags[0x3B].Set();
        Field<bool>(self, 0x1C) = true;
    }
}
}

struct DeliveryWindow {
    u8 prefix[0x1B28];
    GameTime begin;
    GameTime end;
    u8 reserved[0x207C - 0x1B38];
    PriorityMask flags;
};

extern "C" {
extern void* gOrderManager;
bool HasShipmentStock(void*);
bool HasPendingAnimalSale(void*);
bool MatchesDeliverySchedule(void*, s32);

void TryQueueShipmentSettlement(void* self) {
    u8* save = gSaveGame;
    DeliveryWindow& data = Field<DeliveryWindow>(gSaveGame, 0x10000);
    u8* orders = &Field<u8>(gOrderManager, 0);
    GameTime* clock = gClock;
    if (data.begin <= *clock && data.end >= *clock && Field<s32>(save, 0x2A2AC) == 10 &&
        (HasShipmentStock(orders) || HasPendingAnimalSale(orders)) &&
        (MatchesDeliverySchedule(self, 2) || MatchesDeliverySchedule(self, 3) || MatchesDeliverySchedule(self, 5) ||
         MatchesDeliverySchedule(self, 6))) {
        Field<DeliveryWindow>(save, 0x10000).flags[0x3C].Set();
    }
}

u8* GetActiveFarmOrder(void*);
bool HasOrderNoticeFlag(void*, s32);

bool AreAnimalOrdersClear(void*, bool ignoreKind) {
    void* orders = gOrderManager;
    u8* pending = GetActiveFarmOrder(gSaveGame + 0x11B58);
    s32 count = 0;
    for (s32 index = 0; index < 4; ++index) {
        if (HasOrderNoticeFlag(orders, index)) {
            count = 1;
            break;
        }
    }
    bool hasKind = false;
    if (!ignoreKind) {
        hasKind = pending[0x2F2] != 0x1F;
    }
    if (hasKind || Field<s8>(pending, 0x2F0) != -1 || Field<s8>(pending, 0x2DF) != -1) {
        ++count;
    }
    if (count >= 1) {
        return false;
    }
    return true;
}
}
#endif
