#include "game/Field.h"
#include "game/ScreenEffect.h"

extern "C" {
void SetMusicAndEffectsVolume(s32, s32, s32);
extern void* gSoundManager;

void StartMiniLivingSceneFade(void* self) {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
    if (Field<s32>(self, 0x108) == 1) {
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0xFA);
    }
}

void StartMiniSleepFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0xFA);
}
}
