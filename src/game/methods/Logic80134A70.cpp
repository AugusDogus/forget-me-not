#include "game/Field.h"
#include "game/Task.h"

extern "C" {
extern void* gSaveGame;

bool ClearShipmentSettlementEvent(void*) {
    Field<PriorityMask>(gSaveGame, 0x1207C)[0x3C].value = 0;
    return true;
}
}
