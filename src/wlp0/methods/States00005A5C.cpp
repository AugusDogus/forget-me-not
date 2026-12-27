#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/SceneBoard.h"

extern "C" {
void EnterBoardDisplayState(void*, s32);
u8 IsMinigameDialogueIdle();
void PlaySoundSequence(void*, s32, s32, s32);
s32 FindNextSongSequence(s32, s32, s32);
extern u8* gBoardConsole;
extern u8* gSoundManager;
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
