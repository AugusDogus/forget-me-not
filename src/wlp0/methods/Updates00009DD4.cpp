#include "game/Field.h"

extern "C" {
void EnterMinigameTimerState(s32, s32);
void EnterDrinkPlayerState(s32, s32);
void PlaySoundEffect(void*, s32, s32);
void* FindNextSongSequence(s32, s32, s32);
void StopAllSoundEffects(s32);
extern void* gRuntimeState;
extern void* gSoundManager;
void sndSeqContinue(s32);
void sndSeqPause(s32);

void PauseDrinkRound(void* self) {
    void* value;

    Field<s8>(Field<void*>(self, 0x40), 0x4C) = 1;
    EnterMinigameTimerState(Field<s32>(self, 0x38), 1);
    EnterDrinkPlayerState(Field<s32>(self, 0x24), 1);
    EnterDrinkPlayerState(Field<s32>(self, 0x28), 1);
    StopAllSoundEffects(Field<s32>(gSoundManager, 0x54));
    PlaySoundEffect(gSoundManager, 0xFC, 0);
    sndSeqPause(Field<s32>(FindNextSongSequence(Field<s32>(gSoundManager, 0x54), 0x13, 0), 0x18));
    value = Field<void*>(self, 0x34);
    Field<s8>((void*)value, 0x100) = 0;
}

void ResumeDrinkRound(void* self) {
    void* value;

    Field<s8>(Field<void*>(self, 0x40), 0x4C) = 0;
    EnterMinigameTimerState(Field<s32>(self, 0x38), 2);
    sndSeqContinue(Field<s32>(FindNextSongSequence(Field<s32>(gSoundManager, 0x54), 0x13, 0), 0x18));
    value = Field<void*>(self, 0x34);
    Field<s8>((void*)value, 0x100) = 1;
}

void RecordDrinkWin() {
    Field<s8>((void*)gRuntimeState, 0x544) = 1;
}

void RecordDrinkLoss() {
    Field<s8>((void*)gRuntimeState, 0x544) = 0;
}
}
