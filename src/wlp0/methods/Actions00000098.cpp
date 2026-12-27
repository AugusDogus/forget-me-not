#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp0/BoardCursor.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/SceneTomb.h"
#include "wlp0/states/ObjectSyoMini.h"
#endif

extern "C" {
void TryOpenMinigameDialogue(s32, s32);
#ifdef AWL_HOST
void ResetBoardDisplay(BoardPlay*);
#else
void ResetBoardDisplay(s32);
void ResetBoardGame(s32);
#endif
#ifndef AWL_HOST
void EnterMinigameTimerState(s32, s32);
void SetMinigameTimeLimit(s32, s32);
#endif
#ifdef AWL_HOST
s32 EnterBoardPlayerState(MiniStates8036F410*, s32);
void RegisterDrawTask(s32, void*, s32);
#else
void EnterBoardPlayerState(s32, s32);
void RegisterDrawTask(s32, void*, s32);
extern s32 gBoardConsole;
extern s32 gBoardGame;
#endif
extern void* gDialogTask;
extern s32 gTasksAlias;

#ifdef AWL_HOST
bool IsEventMessageFinished(const void*);
s32 GetEventMessageAnswer(const void*);
bool IsMinigameDialogueIdle() { return IsEventMessageFinished(gDialogTask); }
s32 GetMinigameDialogueChoice() { return GetEventMessageAnswer(gDialogTask); }
#else
bool IsMinigameDialogueIdle() {
    return Field<s32>(gDialogTask, 0x48) == 0;
}

s32 GetMinigameDialogueChoice() {
    return Field<s32>(gDialogTask, 0x1C0);
}
#endif
#ifndef AWL_HOST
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

#endif
#ifdef AWL_HOST
s32 EnterTombPlayerState(ObjectSyoMini*, s32);

void BeginTombIntro(SceneTomb* self) {
    self->score = self->strokes = 0;
    TryOpenMinigameDialogue(0, 0x11);
    EnterMinigameTimerState(self->timer, 0);
    SetMinigameTimeLimit(self->timer, 60);
}

void BeginTombGameplay(SceneTomb* self) {
    EnterMinigameTimerState(self->timer, 2);
    self->timer->countUp = false;
    self->timer->visible = true;
    EnterTombPlayerState(self->actor, 3);
}

void ShowTombTimeoutDialogue(SceneTomb* self) {
    self->timer->visible = false;
    TryOpenMinigameDialogue(2, 0x11);
}

void ShowTombSuccessDialogue(SceneTomb* self) {
    self->timer->visible = false;
    TryOpenMinigameDialogue(1, 0x11);
}
#else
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
#endif
#ifdef AWL_HOST
void BeginBoardTutorialIntro(SceneBoard* self) {
    ResetBoardGame(self->game);
    ResetBoardDisplay(self->display);
    EnterBoardPlayerState(self->playerFirst ? self->second : self->first, 3);
    TryOpenMinigameDialogue(0x18, self->opponent);
}

void AskToRepeatBoardTutorial(SceneBoard* self) {
    TryOpenMinigameDialogue(0x23, self->opponent);
    self->step = 0;
}
}
#else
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
#endif
