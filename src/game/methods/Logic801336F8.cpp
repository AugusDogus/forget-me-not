#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/OrderManager.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
u8* GetActiveFarmOrder(void*);
#endif
s32 GetHorseId(void*);
s32 CheckBarnOrderCapacity(s32);
bool MatchesDeliverySchedule(void*, s32);

void TryQueueHorseDelivery(void* self) {
    GameClock* clock = gClock;
#ifdef AWL_HOST
    const OrderList::Data& pending = ActiveFarmOrder().orders.data;
    if (pending.purchase != OrderList::NoKind || pending.service.slot != -1) return;
    GameTime start;
    start.Set(0, 0, 1, 0, 0, 0, 0);
#else
    u8* pending = GetActiveFarmOrder(gSaveGame + 0x11B58);
    GameTime start;
    start.Set(0, 0, 1, 0, 0, 0, 0);
    if (pending[0x2F2] != 0x1F) {
        return;
    }
    if (Field<s8>(pending, 0x2F0) != -1) {
        return;
    }
#endif
    if (start > GameTime(*clock)) {
        return;
    }
#ifdef AWL_HOST
    if (GetHorseId(&gSaveGame->animals) != -1) {
#else
    if (GetHorseId(gSaveGame + 0x27E60) != -1) {
#endif
        return;
    }
    if (CheckBarnOrderCapacity(-1) != 0) {
        return;
    }
    for (s32 index = 0; index < 8; ++index) {
        if (MatchesDeliverySchedule(self, index)) {
#ifdef AWL_HOST
            gSaveGame->eventFlags.story.Set(0x41);
#else
            Field<PriorityMask>(gSaveGame, 0x1207C)[0x41].Set();
#endif
        }
    }
}
}
