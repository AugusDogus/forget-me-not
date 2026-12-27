#ifdef AWL_HOST
#include "game/RoomFacility.h"
#include "wlp2/states/RoomObjectFacility.h"
#include "sdk/boot.h"
#endif
#include "game/Field.h"

struct ScreenFade;
struct RoomObjectFacility;

struct FadeColor {
    u8 r, g, b, a;
};

extern "C" {
void StartScreenFadeToColor(ScreenFade*, const FadeColor*, f32, bool, bool);
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
#endif
extern FadeColor lbl_3_rodata_18F4;
extern FadeColor lbl_3_rodata_18FC;
extern ScreenFade* gScreenEffectsAlias;
extern void* gSoundManager;

void StartRoomLivingSceneFade(RoomObjectFacility* self) {
    FadeColor black = lbl_3_rodata_18F4;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
#ifdef AWL_HOST
    if (self->item == 1) {
        SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 250);
#else
    if (Field<s32>(self, 0x108) == 1) {
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
#endif
    }
}

void StartRoomSleepFade() {
    FadeColor black = lbl_3_rodata_18FC;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 250);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
#endif
}
}
