#include "game/Field.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

bool ClearShipmentSettlementEvent(void*) {
#ifdef AWL_HOST
    gSaveGame->eventFlags.story.Set(0x3C, false);
#else
    Field<PriorityMask>(gSaveGame, 0x1207C)[0x3C].value = 0;
#endif
    return true;
}
}
