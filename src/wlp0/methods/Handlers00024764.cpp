#include "game/Field.h"
#include "game/ScreenEffect.h"

#ifdef AWL_HOST
#include "sdk/boot.h"
#include "wlp0/states/MiniObjectFacility.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
#endif
extern void* gSoundManager;

#ifdef AWL_HOST
void StartMiniLivingSceneFade(MiniObjectFacility* self) {
#else
void StartMiniLivingSceneFade(void* self) {
#endif
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
#ifdef AWL_HOST
    if (self->item == 1) {
        SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 0xFA);
#else
    if (Field<s32>(self, 0x108) == 1) {
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0xFA);
#endif
    }
}

void StartMiniSleepFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 0xFA);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0xFA);
#endif
}
}
