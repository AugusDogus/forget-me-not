#include "game/Field.h"

extern "C" {
s32 FindSavedResident(s32, s32);
s32 ResidentProfileValue(s32, s32);
extern s32 gSaveGame;

s32 GetSepiliaFriendshipModifier() {
    u32 value;

    value = ResidentProfileValue(FindSavedResident(gSaveGame, 0xD), 0);
    if (value >= 0x32U) {
        return (s32)(0.5f * (f32)(value - 0x32));
    }
    return (s32)(-1.5f + (0.03f * (f32)value));
}
}
