#include "game/Field.h"

#ifdef AWL_HOST
#include "game/RoomObjects.h"
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/SceneDrink.h"

extern "C" {
s32 EnterDrinkPlayerState(DrinkPlayer*, s32);
u8 StopAllSoundEffects(SoundControl*);
void sndSeqContinue(u32);
void sndSeqPause(u32);

void PauseDrinkRound(SceneDrink* self) {
    self->overlay->active = true;
    EnterMinigameTimerState(self->timer, 1);
    EnterDrinkPlayerState(self->actors[0], 1);
    EnterDrinkPlayerState(self->actors[1], 1);
    StopAllSoundEffects(gSoundManager->voices);
    PlaySoundEffect(gSoundManager, 0xFC, NULL);
    SoundVoice* song = FindNextSongSequence(gSoundManager->voices, 0x13, NULL);
    if (song) sndSeqPause(song->handle);
    self->room->enabled = false;
}

void ResumeDrinkRound(SceneDrink* self) {
    self->overlay->active = false;
    EnterMinigameTimerState(self->timer, 2);
    SoundVoice* song = FindNextSongSequence(gSoundManager->voices, 0x13, NULL);
    if (song) sndSeqContinue(song->handle);
    self->room->enabled = true;
}

void RecordDrinkWin() { gRuntimeState->field544 = true; }
void RecordDrinkLoss() { gRuntimeState->field544 = false; }
}
#else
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
#endif
