#include "game/Field.h"
#include "game/ScreenEffect.h"

extern "C" {
void SetMusicAndEffectsVolume(s32, s32, s32);
extern void* gSoundManager;

void StartDrinkSceneFadeOut() {
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 2.0f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0x7D0);
}
}
