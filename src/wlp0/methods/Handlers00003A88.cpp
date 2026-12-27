#include "game/Field.h"
#include "game/ScreenEffect.h"
#ifdef AWL_HOST
#include "sdk/boot.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
#endif
extern void* gSoundManager;

void StartTombFadeOut() {
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 2.0f, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 0x7D0);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0x7D0);
#endif
}

void BeginBoardFadeIn() {
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 2.0f, false, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0x7F, 0x7D0);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0x7F, 0x7D0);
#endif
}

void BeginBoardFadeOut() {
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 2.0f, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0x7F, 0x7D0);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0x7F, 0x7D0);
#endif
}
}
