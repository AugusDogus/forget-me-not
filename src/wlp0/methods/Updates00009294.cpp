#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "sdk/boot.h"
#include "wlp0/states/SceneDrink.h"

extern "C" {
bool IsSongArchiveLoaded(void*, u16);
void PollDrinkMusicReady(SceneDrink* self) {
    if (!self->musicReady) self->musicReady = IsSongArchiveLoaded(AwlGetSoundArchives(gSoundManager), 0x13);
}
}
#else
extern "C" {
s32 IsSongArchiveLoaded(s32, s32);
extern u8* gSoundManager;

void PollDrinkMusicReady(u8* self) {
    u8* value;

    value = gSoundManager;
    if (Field<u8>(self, 0xB6) == 0) {
        value = (u8*)IsSongArchiveLoaded(Field<s32>(value, 0x50), 0x13);
        if ((u8)value != 0) {
            Field<u8>(self, 0xB6) = 1U;
        }
    }
}
}
#endif
