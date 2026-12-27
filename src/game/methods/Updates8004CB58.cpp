#include "game/PlayerStatus.h"

extern "C" {
void AddGameTimeMinutes(GameTime*, u32);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime&);
extern GameTime* gClockAlias;
extern s32 lbl_80346AFC;

u8 CheckPlayerCriticalHungerWarning(PlayerStatus* status) {
    if (status->fullness.value * lbl_80346AFC / 1350000 <= 10) {
        status->hungerWarning = 1;
        if (!status->criticalHungerWarning) {
            CopyCurrentGameTime(&status->nextHungerWarning);
            AddGameTimeMinutes(&status->nextHungerWarning, 60);
            return 1;
        }
        if (IsGameTimeAtOrBefore(&status->nextHungerWarning, *gClockAlias)) {
            CopyCurrentGameTime(&status->nextHungerWarning);
            AddGameTimeMinutes(&status->nextHungerWarning, 60);
            return 1;
        }
        return 0;
    }
    status->criticalHungerWarning = 0;
    return 0;
}
}
