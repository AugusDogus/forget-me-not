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
