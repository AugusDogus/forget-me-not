#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" s32 CheckFarmOrderEventWindows(PendingOrder*);

extern "C" void CheckScheduledFarmOrderEvents(void*) {
    CheckFarmOrderEventWindows(&gSaveGame->pendingOrder);
}
#else
#include "game/Field.h"

extern "C" {
void CheckFarmOrderEventWindows(s32);
extern s32 gSaveGame;

void CheckScheduledFarmOrderEvents() {
    CheckFarmOrderEventWindows(gSaveGame + 0x11B58);
}
}
#endif
