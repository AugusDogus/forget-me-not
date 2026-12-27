#include "dolphin/gx/GXStruct.h"
#include "game/Field.h"
#include "game/FrameEvents.h"

struct ScreenFade;
struct SoundStudio;

struct SoundSystem {
    u8 field00[0x4C];
    SoundStudio* studio;
};

struct CoopFeed {
    s32 amount;
    s32 maximum;
};

extern "C" {
void StartScreenFadeToColor(ScreenFade*, GXColor, f32, bool, bool);
void SetMusicAndEffectsVolume(SoundStudio*, s32, s32);
extern GXColor lbl_3_rodata_18E8;
extern GXColor lbl_3_rodata_1900;
extern ScreenFade* gScreenEffectsAlias;
extern void* gSaveGame;
extern SoundSystem* gSoundManager;
extern GameClock* gClockAlias;

void StartRoomFacilitySceneFade() {
    const f32 seconds = 1.0f;
    const s32 milliseconds = s32(seconds * 1000);
    const s32 mute = 0;
    StartScreenFadeToColor(gScreenEffectsAlias, lbl_3_rodata_18E8, seconds, true, false);
    SetMusicAndEffectsVolume(gSoundManager->studio, mute, milliseconds);
    gClockAlias->running = false;
}

void StartRoomTelevisionEntryFade() {
    StartScreenFadeToColor(gScreenEffectsAlias, lbl_3_rodata_1900, 0.25f, true, false);
    gClockAlias->running = false;
}

void RefillRoomCoopFeed() {
    CoopFeed& feed = Field<CoopFeed>(gSaveGame, 0x124A8);
    feed.amount = feed.maximum;
}
}
