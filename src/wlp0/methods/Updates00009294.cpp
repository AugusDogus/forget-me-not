#include "game/Field.h"

extern "C" {
s32 IsSongArchiveLoaded(s32, s32);
extern u8* gSoundManager;

void PollDrinkMusicReady(u8* self) {
    u8* value;

    value = gSoundManager;
    if (Field<u8>(self, 0xB6) == 0) {
#ifdef AWL_HOST
        if (static_cast<u8>(IsSongArchiveLoaded(Field<s32>(value, 0x50), 0x13)) != 0) {
#else
        value = (u8*)IsSongArchiveLoaded(Field<s32>(value, 0x50), 0x13);
        if ((u8)value != 0) {
#endif
            Field<u8>(self, 0xB6) = 1U;
        }
    }
}
}
