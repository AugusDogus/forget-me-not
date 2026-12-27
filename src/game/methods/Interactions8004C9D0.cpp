#include "game/Field.h"

struct PlayerStatus;

extern "C" {
extern s32 lbl_80346AE0;

bool IsPlayerStaminaCritical(const PlayerStatus* self) {
    s32 stamina = Field<s32>(self, 4);
    u8 critical = stamina * lbl_80346AE0 / 100000 <= 10;
    return critical;
}
}
