#include "game/Field.h"

#ifdef AWL_HOST
#include "game/PlayerStatus.h"
#else
struct PlayerStatus;
#endif

extern "C" {
extern s32 lbl_80346AE0;

bool IsPlayerStaminaCritical(const PlayerStatus* self) {
#ifdef AWL_HOST
    s32 stamina = self->stamina.value;
#else
    s32 stamina = Field<s32>(self, 4);
#endif
    u8 critical = stamina * lbl_80346AE0 / 100000 <= 10;
    return critical;
}
}
