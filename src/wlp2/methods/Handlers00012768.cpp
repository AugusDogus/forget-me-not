#include "game/Field.h"

struct ScreenFade;
struct RoomObjectFacility;

struct FadeColor {
    u8 r, g, b, a;
};

extern "C" {
void StartScreenFadeToColor(ScreenFade*, const FadeColor*, f32, bool, bool);
void SetMusicAndEffectsVolume(s32, s32, s32);
extern FadeColor lbl_3_rodata_18F4;
extern FadeColor lbl_3_rodata_18FC;
extern ScreenFade* gScreenEffectsAlias;
extern void* gSoundManager;

void StartRoomLivingSceneFade(RoomObjectFacility* self) {
    FadeColor black = lbl_3_rodata_18F4;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
    if (Field<s32>(self, 0x108) == 1) {
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
    }
}

void StartRoomSleepFade() {
    FadeColor black = lbl_3_rodata_18FC;
    StartScreenFadeToColor(gScreenEffectsAlias, &black, 0.25f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 250);
}
}
