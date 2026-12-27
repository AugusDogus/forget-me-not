#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RoomActors.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" bool TryStartEventIfAllowed(EventManager*, s32, s32, s32);

extern "C" void TryQueueFoodStockRoomDelivery(PendingOrder*) {
    const s32* rooms = gSaveGame->rooms;
    if (rooms[0] == 10 && rooms[7] != 10 && !gRuntimeState->field3F0) {
        u8 schedule = SavedResident(gSaveGame, 7)->dailySchedule;
        if (schedule < 8) {
            TryStartEventIfAllowed(gEventManager, 0x138, 0, 0);
        }
    }
}
#else
#include "game/Field.h"

extern "C" {
extern void* gRuntimeState;
extern void* gEventManager;
extern void* gSaveGame;
bool MatchesDeliverySchedule(void*, s32);
s32 TryStartEventIfAllowed(void*, s32, s32, s32);

void TryQueueFoodStockRoomDelivery(void* self) {
    u8* state = &Field<u8>(gRuntimeState, 0);
    void* save = gSaveGame;
    if (Field<s32>(save, 0x2A290) == 10 && Field<s32>(save, 0x2A2AC) != 10 &&
        !Field<bool>(state, 0x3F0)) {
        for (s32 i = 0; i < 8; ++i) {
            if (MatchesDeliverySchedule(self, i)) {
                TryStartEventIfAllowed(gEventManager, 0x138, 0, 0);
            }
        }
    }
}
}
#endif
