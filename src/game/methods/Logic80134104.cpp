#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/OrderManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" {
bool ResetPendingFarmOrders(OrderManager*);
bool PrepareFarmShipment(OrderManager*);
bool ProcessOrderedAnimalSale(OrderManager*);
s32 StageScheduledAnimalOrders(OrderManager*);
bool SettleFarmShipment(OrderManager*);
bool ClearShipmentSettlementEvent(void*);
bool TryStartEventIfAllowed(EventManager*, s32, s32, s32);
s32 PollAnimalOrderEvent(PendingOrder*);

s32 UpdateScheduledFarmOrders(OrderManager* self, u32 events) {
    if (!(events & 4)) return 0;
    SaveGame* save = gSaveGame;
    OrderSchedule& schedule = save->orderSchedule;
    const GameTime& now = *gClock;
    if (schedule.reset && schedule.pickupStart <= now) {
        ResetPendingFarmOrders(self);
        schedule.reset = false;
    }
    if (schedule.enabled[0] && schedule.saleStart <= now) {
        PrepareFarmShipment(self);
        schedule.enabled[0] = false;
    }
    if (schedule.enabled[1] && schedule.saleEnd <= now) {
        ProcessOrderedAnimalSale(self);
        schedule.enabled[1] = false;
    }
    if (schedule.enabled[2] && schedule.delivery <= now) {
        StageScheduledAnimalOrders(self);
        schedule.enabled[2] = false;
    }
    if (schedule.enabled[3] && schedule.settlementStart <= now) {
        SettleFarmShipment(self);
        schedule.enabled[3] = false;
    }
    if (schedule.enabled[4] && schedule.settlementEnd <= now) {
        ClearShipmentSettlementEvent(self);
        schedule.enabled[4] = false;
    }
    if (schedule.enabled[5] && schedule.pickupStart <= now) {
        if (save->rooms[0] == 10 && save->rooms[7] != 10 && !gRuntimeState->field3F0) {
            TryStartEventIfAllowed(gEventManager, 0x136, 0, 0);
        }
        schedule.enabled[5] = false;
    }
    if (schedule.enabled[6]) {
        if (schedule.pickupEnd <= now) {
            save->eventFlags.story.Set(0x3A, false);
            save->eventFlags.story.Set(0x3B, false);
            schedule.enabled[6] = false;
        }
        PollAnimalOrderEvent(&save->pendingOrder);
    }
    return 0;
}
}
#else
struct DailyOrders {
    u8 prefix[0x1B10];
    GameTime dates[7];
    bool reset;
    bool enabled[7];
};

struct OrderFlags {
    u8 prefix[0x207C];
    PriorityMask flags;
};

struct PendingOrders;

extern "C" {
extern u8* gSaveGame;
extern void* gRuntimeState;
extern void* gEventManager;
bool ResetPendingFarmOrders(PendingOrders*);
bool PrepareFarmShipment(void*);
bool ProcessOrderedAnimalSale(void*);
s32 StageScheduledAnimalOrders(void*);
bool SettleFarmShipment(void*);
bool ClearShipmentSettlementEvent(void*);
s32 TryStartEventIfAllowed(void*, s32, s32, s32);
s32 PollAnimalOrderEvent(void*);

s32 UpdateScheduledFarmOrders(PendingOrders* self, u32 events) {
    if (events & 4) {
        u8* pending = &Field<u8>(gSaveGame, 0x11B58);
        DailyOrders& schedule = Field<DailyOrders>(gSaveGame, 0x10000);
        GameClock* clock = gClock;
        if (schedule.reset && schedule.dates[5] <= GameTime(*clock)) {
            ResetPendingFarmOrders(self);
            schedule.reset = false;
        }
        if (schedule.enabled[0] && schedule.dates[0] <= GameTime(*clock)) {
            PrepareFarmShipment(self);
            schedule.enabled[0] = false;
        }
        if (schedule.enabled[1] && schedule.dates[1] <= GameTime(*clock)) {
            ProcessOrderedAnimalSale(self);
            schedule.enabled[1] = false;
        }
        if (schedule.enabled[2] && schedule.dates[2] <= GameTime(*clock)) {
            StageScheduledAnimalOrders(self);
            schedule.enabled[2] = false;
        }
        if (schedule.enabled[3] && schedule.dates[3] <= GameTime(*clock)) {
            SettleFarmShipment(self);
            schedule.enabled[3] = false;
        }
        if (schedule.enabled[4] && schedule.dates[4] <= GameTime(*clock)) {
            ClearShipmentSettlementEvent(self);
            schedule.enabled[4] = false;
        }
        if (schedule.enabled[5] && schedule.dates[5] <= GameTime(*clock)) {
            void* save = gSaveGame;
            void* state = gRuntimeState;
            if (Field<s32>(save, 0x2A290) == 10 && Field<s32>(save, 0x2A2AC) != 10 &&
                !Field<bool>(state, 0x3F0)) {
                TryStartEventIfAllowed(gEventManager, 0x136, 0, 0);
            }
            schedule.enabled[5] = false;
        }
        if (schedule.enabled[6]) {
            if (schedule.dates[6] <= GameTime(*clock)) {
                OrderFlags* save = reinterpret_cast<OrderFlags*>(gSaveGame + 0x10000);
                save->flags[0x3A].value = 0;
                save->flags[0x3B].value = 0;
                schedule.enabled[6] = false;
            }
            PollAnimalOrderEvent(pending);
        }
    }
    return 0;
}
}
#endif
