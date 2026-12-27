#include "game/Field.h"

extern "C" {
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 gDialogTask;
extern u8* gClockAlias;

void OpenFishingSessionPrompt(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x135, -1, 0x70, 0, 0);
    PlayActorMotionSequence(
        Field<s32>(self, 0xBC),
        SelectPlayerActionMotion(self + 0xC0, 0, 0x35, Field<s32>(Field<u8*>(self, 0x135C), 0x144), 0, 4, 0));
}

void PromptFishingSessionExit(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x138, -1, 0x70, 0, 0);
    PlayActorMotionSequence(
        Field<s32>(self, 0xBC),
        SelectPlayerActionMotion(self + 0xC0, 0, 0x35, Field<s32>(Field<u8*>(self, 0x135C), 0x144), 0, 4, 0));
}
}
