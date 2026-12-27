#include "game/Field.h"

extern "C" {
void TryOpenMinigameDialogue(s32, s32);
void ResetBoardDisplay(s32);
void ResetBoardGame(s32);
void EnterMinigameTimerState(s32, s32);
void SetMinigameTimeLimit(s32, s32);
void EnterBoardPlayerState(s32, s32);
void RegisterDrawTask(s32, void*, s32);
extern s32 gBoardConsole;
extern s32 gBoardGame;
extern void* gDialogTask;
extern s32 gTasksAlias;

bool IsMinigameDialogueIdle() {
    return Field<s32>(gDialogTask, 0x48) == 0;
}

s32 GetMinigameDialogueChoice() {
    return Field<s32>(gDialogTask, 0x1C0);
}

s32 QueueMinigameOverlay(u8* self) {
    u8* value;

    value = self;
    if (Field<u8>(value, 0x4C) != 0) {
        if (value != NULL) {
            value += 0x18;
        }
        RegisterDrawTask(gTasksAlias + 0x48, value, 0xC011);
    }
    return 0;
}

void BeginTombIntro(void* self) {
    Field<s32>(self, 0x1C) = 0;
    Field<s32>(self, 0x20) = 0;
    TryOpenMinigameDialogue(0, 0x11);
    EnterMinigameTimerState(Field<s32>(self, 0x34), 0);
    SetMinigameTimeLimit(Field<s32>(self, 0x34), 0x3C);
}

void ShowTombTimeoutDialogue(void* self) {
    Field<s8>(Field<void*>(self, 0x34), 0x50) = 0;
    TryOpenMinigameDialogue(2, 0x11);
}

void ShowTombSuccessDialogue(void* self) {
    Field<s8>(Field<void*>(self, 0x34), 0x50) = 0;
    TryOpenMinigameDialogue(1, 0x11);
}

void BeginBoardTutorialIntro(void* self) {
    ResetBoardGame(gBoardGame);
    ResetBoardDisplay(gBoardConsole);
    if (Field<u8>(self, 0x5C) != 0) {
        EnterBoardPlayerState(Field<s32>(self, 0x50), 3);
    } else {
        EnterBoardPlayerState(Field<s32>(self, 0x4C), 3);
    }
    if (Field<u8>(self, 0x5C) != 0) {
        TryOpenMinigameDialogue(0x18, 0x17);
        return;
    }
    TryOpenMinigameDialogue(0x18, 0x16);
}

void AskToRepeatBoardTutorial(void* self) {
    if (Field<u8>(self, 0x5C) != 0) {
        TryOpenMinigameDialogue(0x23, 0x17);
    } else {
        TryOpenMinigameDialogue(0x23, 0x16);
    }
    Field<s32>(self, 0x28) = 0;
}
}
