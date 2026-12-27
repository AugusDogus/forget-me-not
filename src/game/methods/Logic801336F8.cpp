#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

extern "C" {
extern u8* gSaveGame;
u8* GetActiveFarmOrder(void*);
s32 GetHorseId(void*);
s32 CheckBarnOrderCapacity(s32);
bool MatchesDeliverySchedule(void*, s32);

void TryQueueHorseDelivery(void* self) {
    GameClock* clock = gClock;
    u8* pending = GetActiveFarmOrder(gSaveGame + 0x11B58);
    GameTime start;
    start.Set(0, 0, 1, 0, 0, 0, 0);
    if (pending[0x2F2] != 0x1F) {
        return;
    }
    if (Field<s8>(pending, 0x2F0) != -1) {
        return;
    }
    if (start > GameTime(*clock)) {
        return;
    }
    if (GetHorseId(gSaveGame + 0x27E60) != -1) {
        return;
    }
    if (CheckBarnOrderCapacity(-1) != 0) {
        return;
    }
    for (s32 index = 0; index < 8; ++index) {
        if (MatchesDeliverySchedule(self, index)) {
            Field<PriorityMask>(gSaveGame, 0x1207C)[0x41].Set();
        }
    }
}
}
