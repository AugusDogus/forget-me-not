#include "dolphin/gx/GXStruct.h"
#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "sdk/boot.h"
#endif

struct ScreenFade;

#ifndef AWL_HOST
struct SoundStudio;

struct SoundSystem {
    u8 field00[0x4C];
    SoundStudio* studio;
};

struct CoopFeed {
    s32 amount;
    s32 maximum;
};
#endif

extern "C" {
void StartScreenFadeToColor(ScreenFade*, GXColor, f32, bool, bool);
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
extern void* gSoundManager;
#else
void SetMusicAndEffectsVolume(SoundStudio*, s32, s32);
extern SoundSystem* gSoundManager;
extern void* gSaveGame;
#endif
extern GXColor lbl_3_rodata_18E8;
extern GXColor lbl_3_rodata_1900;
extern ScreenFade* gScreenEffectsAlias;
extern GameClock* gClockAlias;

void StartRoomFacilitySceneFade() {
    const f32 seconds = 1.0f;
    const s32 milliseconds = s32(seconds * 1000);
    const s32 mute = 0;
    StartScreenFadeToColor(gScreenEffectsAlias, lbl_3_rodata_18E8, seconds, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), mute, milliseconds);
#else
    SetMusicAndEffectsVolume(gSoundManager->studio, mute, milliseconds);
#endif
    gClockAlias->running = false;
}

void StartRoomTelevisionEntryFade() {
    StartScreenFadeToColor(gScreenEffectsAlias, lbl_3_rodata_1900, 0.25f, true, false);
    gClockAlias->running = false;
}

void RefillRoomCoopFeed() {
#ifdef AWL_HOST
    FeedAmount& feed = gSaveGame->coopFeed.feed;
    feed.value = feed.maximum;
#else
    CoopFeed& feed = Field<CoopFeed>(gSaveGame, 0x124A8);
    feed.amount = feed.maximum;
#endif
}
}
