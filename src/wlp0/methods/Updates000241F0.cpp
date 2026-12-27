#include "game/Field.h"
#include "game/ScreenEffect.h"

extern "C" {
void SetMusicAndEffectsVolume(s32, s32, s32);
extern u8* gSaveGame;
extern void* gSoundManager;
extern void* gClockAlias;

void StartMiniFacilitySceneFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 1.0f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0x3E8);
    Field<s8>((void*)gClockAlias, 8) = 0;
}

void StartMiniTelevisionEntryFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
    Field<s8>((void*)gClockAlias, 8) = 0;
}

void RefillMiniCoopFeed() {
    Field<s32>(gSaveGame, 0x124A8) = Field<s32>(gSaveGame, 0x124AC);
}
}
