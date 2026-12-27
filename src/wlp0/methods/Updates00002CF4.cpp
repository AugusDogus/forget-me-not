#include "game/Field.h"

extern "C" {
void EnterMinigameTimerState(s32, s32);
void EnterTombPlayerState(s32, s32);
void PlaySoundEffect(void*, s32, s32);
void* FindNextSongSequence(s32, s32, s32);
extern void* gSoundManager;
void sndSeqContinue(s32);
void sndSeqPause(s32);

void PauseTombGame(void* self) {
    void* value;

    Field<s8>(Field<void*>(self, 0x3C), 0x4C) = 1;
    EnterMinigameTimerState(Field<s32>(self, 0x34), 1);
    EnterTombPlayerState(Field<s32>(self, 0x24), 1);
    PlaySoundEffect(gSoundManager, 0xFC, 0);
    sndSeqPause(Field<s32>(FindNextSongSequence(Field<s32>(gSoundManager, 0x54), 0x12, 0), 0x18));
    value = Field<void*>(self, 0x28);
    Field<s8>((void*)value, 0x208) = 1;
}

void ResumeTombGame(void* self) {
    void* value;

    Field<s8>(Field<void*>(self, 0x3C), 0x4C) = 0;
    EnterMinigameTimerState(Field<s32>(self, 0x34), 2);
    sndSeqContinue(Field<s32>(FindNextSongSequence(Field<s32>(gSoundManager, 0x54), 0x12, 0), 0x18));
    value = Field<void*>(self, 0x28);
    Field<s8>((void*)value, 0x208) = 0;
}
}
