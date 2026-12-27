#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "wlp0/states/MiniCommon.h"

struct Dialog;
typedef void (Dialog::*DialogAction)();

extern "C" {
extern DialogAction messagePlaybackHandlers[6];
extern u8* gDialogTask;
void SetMessagePlaybackState(void*, s32);

void ResumePausedMinigameDialogue() {
    u8* dialog = gDialogTask;
    if (Field<DialogAction>(dialog, 0x308) == messagePlaybackHandlers[4]) {
        SetMessagePlaybackState(dialog + 0xCC, 0);
    }
}

bool IsMinigameDialoguePaused() {
    return Field<DialogAction>(gDialogTask, 0x308) == messagePlaybackHandlers[4];
}

void OSResetStopwatch(void*);
void OSStopStopwatch(void*);
extern const u32 labelBlack;

void ResetMinigameTimer(u8* self) {
    OSStopStopwatch(self + 0x70);
    OSResetStopwatch(self + 0x70);

    Field<f32>(self, 0x68) = 0.0f;
    Field<s32>(self, 0x60) = 0;
    Field<s32>(self, 0x64) = 0;
    Field<u32>(Field<void*>(self, 0xC0), 0x58) = labelBlack;
}

s32 EnterMinigameTimerState(MiniCommon*, s32);
void ResetTombPlayerPose(void*);
void SetMusicAndEffectsVolume(s32, s32, s32);
extern void* gSoundManager;

void StartTombFadeIn(void* self) {
    ResetTombPlayerPose(Field<void*>(self, 0x24));
    EnterMinigameTimerState(Field<MiniCommon*>(self, 0x34), 0);
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 2.0f, false, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0x7F, 2000);
}
}
