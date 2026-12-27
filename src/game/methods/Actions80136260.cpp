#include "game/Field.h"

extern "C" {
void CheckFarmOrderEventWindows(s32);
extern s32 gSaveGame;

void CheckScheduledFarmOrderEvents() {
    CheckFarmOrderEventWindows(gSaveGame + 0x11B58);
}
}
