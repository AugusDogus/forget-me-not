#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
ResidentRecord* FindSavedResident(SaveGame*, s32);
u32 ResidentProfileValue(const ResidentRecord*, s32);
#else
s32 FindSavedResident(s32, s32);
s32 ResidentProfileValue(s32, s32);
extern s32 gSaveGame;
#endif

s32 GetSepiliaFriendshipModifier() {
    u32 value;

    value = ResidentProfileValue(FindSavedResident(gSaveGame, 0xD), 0);
    if (value >= 0x32U) {
        return (s32)(0.5f * (f32)(value - 0x32));
    }
    return (s32)(-1.5f + (0.03f * (f32)value));
}
}
