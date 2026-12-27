#include "game/Field.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/PlayerStatus.h"
#else
struct PlayerStatus;
#endif

extern "C" {
u8 IsGameTimeAfter(const GameTime*, const GameTime*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
s32 GetPlayerAwakeStaminaFactor(PlayerStatus*);
extern GameTime* gClockAlias;

u8 HasPlayerReachedAwakeLimit(const PlayerStatus* player) {
#ifdef AWL_HOST
    return IsGameTimeAtOrBefore(&player->awakeLimit, gClockAlias) != 0;
#else
    return IsGameTimeAtOrBefore(&Field<GameTime>(player, 0x12C), gClockAlias) != 0;
#endif
}

u8 CheckPlayerSleepinessWarning(PlayerStatus* player) {
#ifdef AWL_HOST
    if (IsGameTimeAfter(&player->sleepinessTime, gClockAlias) != 0) {
        return 0;
    }
    u8& warning = player->sleepinessWarning;
#else
    if (IsGameTimeAfter(&Field<GameTime>(player, 0x134), gClockAlias) != 0) {
        return 0;
    }
    u8& warning = Field<u8>(player, 0x15C);
#endif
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
