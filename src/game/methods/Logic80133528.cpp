#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RoomActors.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" bool TryStartEventIfAllowed(EventManager*, s32, s32, s32);

extern "C" void TryQueueDeliveryOutsideOrderRooms(PendingOrder*) {
    const s32* rooms = gSaveGame->rooms;
    if (rooms[0] != 10 && rooms[0] != 12 && !gRuntimeState->field3F0) {
        u8 schedule = SavedResident(gSaveGame, 7)->dailySchedule;
        if (schedule == 0 || schedule == 1 || schedule == 4 || schedule == 7) {
            TryStartEventIfAllowed(gEventManager, 0x13A, 0, 0);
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

void TryQueueDeliveryOutsideOrderRooms(void* self) {
    void* save = gSaveGame;
    void* state = gRuntimeState;
    if (Field<s32>(save, 0x2A290) != 10 && Field<s32>(save, 0x2A290) != 12 &&
        !Field<bool>(state, 0x3F0)) {
        if (MatchesDeliverySchedule(self, 0) || MatchesDeliverySchedule(self, 1) || MatchesDeliverySchedule(self, 4) ||
            MatchesDeliverySchedule(self, 7)) {
            TryStartEventIfAllowed(gEventManager, 0x13A, 0, 0);
        }
    }
}
}
#endif
