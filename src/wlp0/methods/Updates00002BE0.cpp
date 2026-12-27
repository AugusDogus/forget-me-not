#include "game/Field.h"

#ifdef AWL_HOST
#include "sdk/boot.h"
#include "wlp0/states/SceneBoard.h"
#include "wlp0/states/SceneTomb.h"

extern "C" {
bool IsSongArchiveLoaded(void*, u16);
extern void* gSoundManager;

void PollTombMusicReady(SceneTomb* self) {
    if (!self->musicReady && IsSongArchiveLoaded(AwlGetSoundArchives(gSoundManager), 0x12)) {
        self->musicReady = true;
    }
}

void PollBoardMusicReady(SceneBoard* self) {
    if (!self->musicReady && IsSongArchiveLoaded(AwlGetSoundArchives(gSoundManager), 0x13)) {
        self->musicReady = true;
    }
}
}
#else
extern "C" {
s32 IsSongArchiveLoaded(s32, s32);
extern u8* gSoundManager;

void PollTombMusicReady(u8* self) {
    u8* value;

    value = gSoundManager;
    if (Field<u8>(self, 0x40) == 0) {
        value = (u8*)IsSongArchiveLoaded(Field<s32>(value, 0x50), 0x12);
        if ((u8)value != 0) {
            Field<u8>(self, 0x40) = 1U;
        }
    }
}

void PollBoardMusicReady(u8* self) {
    u8* value;

    value = gSoundManager;
    if (Field<u8>(self, 0x5D) == 0) {
        value = (u8*)IsSongArchiveLoaded(Field<s32>(value, 0x50), 0x13);
        if ((u8)value != 0) {
            Field<u8>(self, 0x5D) = 1U;
        }
    }
}
}
#endif
