#include "game/Field.h"
#include "game/GameTime.h"

struct PlayerStatus;

extern "C" {
u8 IsGameTimeAfter(const GameTime*, const GameTime*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
s32 GetPlayerAwakeStaminaFactor(PlayerStatus*);
extern GameTime* gClockAlias;

u8 HasPlayerReachedAwakeLimit(const PlayerStatus* player) {
    return IsGameTimeAtOrBefore(&Field<GameTime>(player, 0x12C), gClockAlias) != 0;
}

u8 CheckPlayerSleepinessWarning(PlayerStatus* player) {
    if (IsGameTimeAfter(&Field<GameTime>(player, 0x134), gClockAlias) != 0) {
        return 0;
    }
    u8& warning = Field<u8>(player, 0x15C);
    if (GetPlayerAwakeStaminaFactor(player) == 150) {
        if (warning == 0) {
            warning = 1;
        }
    } else {
        warning = 0;
    }
    return warning == 1;
}
}
