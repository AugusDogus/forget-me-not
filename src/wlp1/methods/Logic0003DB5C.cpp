#include "game/ConsoleDream.h"
#include "game/Field.h"
#include "game/MemoryCards.h"
#include "game/ScreenEffect.h"
#include "dolphin/types.h"
#include "game/GameTime.h"

extern "C" {
void PushMenuSoundGroup(s32);

void BeginTitleScreenFadeIn(void* self) {
    PushMenuSoundGroup(0x29);
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 0.25f, false, false);
    Field<s32>(self, 0x5AC) = 1;
}

void FadeOutMenuSequence(s32, s32, s32);

void BeginTitleScreenFadeOut(void* self) {
    if (Field<s32>(self, 0x5C8) != 3) {
        FadeOutMenuSequence(Field<s32>(self, 0x5A0), 0x1D, 500);
    }
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 0.25f, true, false);
    Field<s32>(self, 0x5AC) = 5;
}

s64 OSGetTime();

void StartLogoDisplayTimer(void* self) {
    Field<s64>(self, 0x1B0) = OSGetTime();
    Field<s32>(self, 0x1A4) = 3;
}
}

namespace MemoryCards {
extern "C" {
s32 CARDFormatAsync(s32 channel, Callback callback);
s32 CARDFreeBlocks(s32 channel, s32* freeBytes, s32* freeFiles);

bool ProbeMemoryCards(Manager* self) {
    bool ready = true;
    for (s32 channel = 0; channel < 2; ++channel) {
        if (!ProbeMemoryCardChannel(self, &self->channels[channel], channel)) {
            ready = false;
        }
    }
    return ready;
}

bool FormatMemoryCardAsync(Manager* self, s32 channel, Callback callback) {
    s32 result = CARDFormatAsync(channel, callback);
    self->channels[channel].result = result;
    return !result;
}

bool QueryMemoryCardFreeSpace(Manager* self, s32 channel) {
    s32 result =
        CARDFreeBlocks(channel, &self->channels[channel].freeBytes, &self->channels[channel].freeFiles);
    self->channels[channel].result = result;
    return !result;
}

bool IsMemoryCardFileLimitExceeded(const Manager* self, s32 channel, s32 required) {
    return self->channels[channel].freeFiles - required < 0;
}
}
} // namespace MemoryCards

extern "C" {
extern GameTime wakeTime;
extern void* gSaveGame;

void SetDreamWakeMidnight() {
    wakeTime = Field<GameTime>(gSaveGame, 0x11C9C);
    u32 elapsed =
        wakeTime.Second() + wakeTime.Minute() * 60 + wakeTime.Hour() * 3600;
    wakeTime.AddSeconds(-elapsed);
}
}

namespace ConsoleDream {
extern "C" void ConfigureDreamBeginFrameBlocks(Sleep*);
extern "C" void ConfigureDreamEndFrameBlocks(Sleep*);

void Scene::BeginFrame(u32) {
    if (movie) {
        ConfigureDreamBeginFrameBlocks(&sleep);
    }
}

void Scene::EndFrame(u32) {
    if (movie) {
        ConfigureDreamEndFrameBlocks(&sleep);
    }
}
} // namespace ConsoleDream
