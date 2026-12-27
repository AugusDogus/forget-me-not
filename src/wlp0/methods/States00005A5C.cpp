#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/SceneBoard.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/BoardDisplay.h"

extern "C" {
bool IsMinigameDialogueIdle();
void sndSeqSpeed(s32, s32);

s32 UpdateBoardMatchIntro(SceneBoard* self) {
    if (!self->step) {
        if (IsMinigameDialogueIdle()) {
            EnterBoardDisplayState(self->display, 3);
            ++self->step;
        }
    } else if (self->display->state == 0) {
        PlaySoundSequence(gSoundManager, 0x13, 0x7F, NULL);
        SoundVoice* voice = FindNextSongSequence(gSoundManager->voices, 0x13, NULL);
        if (voice) sndSeqSpeed(voice->handle, 0x100);
        self->musicStarted = true;
        self->Enter(9);
    }
    return 0;
}
}
#else
extern "C" {
void EnterBoardDisplayState(void*, s32);
u8 IsMinigameDialogueIdle();
void PlaySoundSequence(void*, s32, s32, s32);
s32 FindNextSongSequence(s32, s32, s32);
extern u8* gSoundManager;
extern u8* gBoardConsole;
void sndSeqSpeed(s32, s32);

s32 UpdateBoardMatchIntro(SceneBoard* self) {
    s32 value;
    u8* value2;
    u8* value3;

    value = Field<s32>(self, 0x28);
    switch (value) {
    case 0:
        if (IsMinigameDialogueIdle() != 0) {
            EnterBoardDisplayState(gBoardConsole, 3);
            Field<s32>(self, 0x28) = (s32)(Field<s32>(self, 0x28) + 1);
        }
        break;
    case 1:
        if (Field<s32>(gBoardConsole, 0x4C) == 0) {
            value2 = gSoundManager;
            PlaySoundSequence(value2, 0x13, 0x7F, 0);
            value3 = (u8*)FindNextSongSequence(Field<s32>(value2, 0x54), 0x13, 0);
            if (value3 != NULL) {
                sndSeqSpeed(Field<s32>(value3, 0x18), 0x100);
            }
            Field<s8>(self, 0x5E) = 1;
            self->state = 9;
            (self->*sceneBoardTable[self->state].enter)();
            Field<s32>(self, 0x1C) = self->state;
        }
        break;
    }
    return 0;
}
}
#endif
