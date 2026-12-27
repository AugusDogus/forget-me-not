#ifdef AWL_HOST
#include "game/RoomFacility.h"
#include "game/ScreenEffect.h"
#include "wlp2/states/RoomObjectFacility.h"
#include "sdk/boot.h"
#endif
#include "game/Field.h"

struct ScreenFade;
struct RoomObjectFacility;

#ifndef AWL_HOST
struct FadeColor {
    u8 r, g, b, a;
};
#endif

extern "C" {
#ifdef AWL_HOST
extern const GXColor facilityFirstFade, facilitySecondFade;
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void StartScreenFadeToColor(ScreenFade*, const FadeColor*, f32, bool, bool);
void SetMusicAndEffectsVolume(s32, s32, s32);
extern FadeColor lbl_3_rodata_18F4;
extern FadeColor lbl_3_rodata_18FC;
extern ScreenFade* gScreenEffectsAlias;
#endif
extern void* gSoundManager;

void StartRoomLivingSceneFade(RoomObjectFacility* self) {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(facilityFirstFade, 0.25f, true, false);
    if (self->item == 1) {
        SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 250);
#else
    FadeColor black = lbl_3_rodata_18F4;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
    if (Field<s32>(self, 0x108) == 1) {
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
#endif
    }
}

void StartRoomSleepFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(facilitySecondFade, 0.25f, true, false);
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 250);
#else
    FadeColor black = lbl_3_rodata_18FC;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
#endif
}
}
