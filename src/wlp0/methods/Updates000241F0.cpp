#include "game/Field.h"
#include "game/ScreenEffect.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "sdk/boot.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
extern GameClock* gClockAlias;
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
extern u8* gSaveGame;
extern void* gClockAlias;
#endif
extern void* gSoundManager;

void StartMiniFacilitySceneFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 1.0f, true, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 0x3E8);
    gClockAlias->running = false;
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 0x3E8);
    Field<s8>((void*)gClockAlias, 8) = 0;
#endif
}

void StartMiniTelevisionEntryFade() {
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(to, 0.25f, true, false);
#ifdef AWL_HOST
    gClockAlias->running = false;
#else
    Field<s8>((void*)gClockAlias, 8) = 0;
#endif
}

void RefillMiniCoopFeed() {
#ifdef AWL_HOST
    FeedAmount& feed = gSaveGame->coopFeed.feed;
    feed.value = feed.maximum;
#else
    Field<s32>(gSaveGame, 0x124A8) = Field<s32>(gSaveGame, 0x124AC);
#endif
}
}
