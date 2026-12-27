#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "wlp0/states/MiniCommon.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "sdk/boot.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/SceneTomb.h"
extern "C" {
extern ConversationWindow* gDialogTask;
void ResumeEventMessage(ConversationWindow*);

void ResumePausedMinigameDialogue() { ResumeEventMessage(gDialogTask); }

bool IsMinigameDialoguePaused() {
    return gDialogTask->dialog.playback.state == messagePlaybackHandlers[MessagePlayer::Paused];
}
#else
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
#endif
void OSResetStopwatch(void*);
void OSStopStopwatch(void*);
extern const u32 labelBlack;

#ifndef AWL_HOST
void ResetMinigameTimer(u8* self) {
    OSStopStopwatch(self + 0x70);
    OSResetStopwatch(self + 0x70);

    Field<f32>(self, 0x68) = 0.0f;
    Field<s32>(self, 0x60) = 0;
    Field<s32>(self, 0x64) = 0;
    Field<u32>(Field<void*>(self, 0xC0), 0x58) = labelBlack;
}

#endif
s32 EnterMinigameTimerState(MiniCommon*, s32);
void ResetTombPlayerPose(void*);
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
extern void* gSoundManager;
#endif
#ifdef AWL_HOST
void StartTombFadeIn(SceneTomb* self) {
    ResetTombPlayerPose(self->actor);
    EnterMinigameTimerState(self->timer, 0);
#else
void StartTombFadeIn(void* self) {
    ResetTombPlayerPose(Field<void*>(self, 0x24));
    EnterMinigameTimerState(Field<MiniCommon*>(self, 0x34), 0);
#endif
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 2.0f, false, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0x7F, 2000);
#else
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0x7F, 2000);
#endif
}
}
