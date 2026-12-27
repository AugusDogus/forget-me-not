#include "game/Field.h"
#include "game/State.h"
#include "game/Task.h"
#include "wlp0/BoardCursor.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/MiniStates8036F410.h"
#include "wlp0/states/MiniStates8037A77C.h"
#include "wlp0/states/ObjectSyoMini.h"
#include "wlp0/states/SceneTomb.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/MiniScene.h"
#else
struct SoundControl;
struct SequenceVoice;
#endif
extern "C" {
s32 TryOpenMinigameDialogue(s32, s32);
u8 IsMinigameDialogueIdle();
s32 EnterTombPlayerState(ObjectSyoMini*, s32);
s32 EnterTombActionState(MiniAction*, s32);
s32 EnterBoardPlayerState(MiniStates8036F410*, s32);
s32 GetMinigameDialogueChoice();
void RegisterDrawTask(DrawQueue*, DrawTask*, u32);
#ifdef AWL_HOST
void sndSeqPause(u32);
void ResetBoardDisplay(BoardPlay*);
s32 EnterBoardControlState(MiniStates8037A77C*, s32);
#else
SequenceVoice* FindNextSongSequence(SoundControl*, u16, SequenceVoice*);
extern void* gSoundManager;
#endif
extern TaskManager* gTasksAlias;
void sndSeqContinue(u32);

s32 EnterMinigameTimerState(MiniCommon* self, s32 state) {
    self->state = state;
    return (self->*miniCommonTable0[self->state].enter)();
}

s32 BeginMinigameTimerUpdate(MiniCommon* self, StateEvent* event) {
    s32 result = (self->*miniCommonTable0[self->state].handlers[0])(event);
#ifdef AWL_HOST
    if (static_cast<TimerTask*>(self)->visible) {
        gTasks->DrawQueue::Register(self, 0xC00E);
    }
#else
    if (Field<bool>(self, 0x50)) {
        Task* timer = &Field<Task>(self, 0);
        RegisterDrawTask(&Field<DrawQueue>(gTasksAlias, 0x48), timer, 0xC00E);
    }
#endif
    return result;
}

s32 DispatchMinigameWaitEvent(MiniCommon* self, StateEvent* event) {
    return (self->*miniCommonTable1[self->state].handlers[0])(event);
}

s32 EnterMinigameWaitState(MiniCommon* self, s32 state) {
    self->state = state;
    return (self->*miniCommonTable1[self->state].enter)();
}

s32 EnterTombSceneState(SceneTomb* self, s32 state) {
    self->state = state;
    return (self->*sceneTombTable[self->state].enter)();
}

s32 DispatchTombSceneEvent(SceneTomb* self, StateEvent* event) {
    return (self->*sceneTombTable[self->state].handlers[0])(event);
}

static inline void EnterTombState(SceneTomb* self, s32 state) {
    self->state = state;
    (self->*sceneTombTable[self->state].enter)();
}

s32 WaitForTombIntro(SceneTomb* self) {
    if (IsMinigameDialogueIdle()) {
        EnterTombState(self, 3);
    }
    return 0;
}

s32 HandleTombPauseInput(SceneTomb* self) {
    if (padCopyStatus.pressed & 0x1000) {
#ifdef AWL_HOST
        EnterTombPlayerState(self->actor, 2);
#else
        EnterTombPlayerState(Field<ObjectSyoMini*>(self, 0x24), 2);
#endif
        EnterTombState(self, 2);
    }
    return 0;
}

s32 UpdateTombResume(SceneTomb* self) {
    if (padCopyStatus.pressed & 0x1000) {
        EnterTombState(self, 1);
#ifdef AWL_HOST
    } else if (self->actor->state == 3) {
#else
    } else if (Field<ObjectSyoMini*>(self, 0x24)->state == 3) {
#endif
        EnterTombState(self, 3);
    }
    return 0;
}

s32 WaitForTombScoreDialogue(SceneTomb* self) {
    if (IsMinigameDialogueIdle()) {
        EnterTombState(self, 0xB);
    }
    return 0;
}

s32 UpdateTombSuccessAction(SceneTomb* self) {
#ifdef AWL_HOST
    MiniGhost* ghost = self->ghost;
#else
    MiniAction*& ghost = Field<MiniAction*>(self, 0x2C);
#endif
    if (ghost->state == 0) {
        EnterTombState(self, 4);
    }
    if (ghost->state == 3) {
        TryOpenMinigameDialogue(7, 0x12);
        EnterTombActionState(ghost, 4);
    }
    if (ghost->state == 4 && IsMinigameDialogueIdle()) {
        EnterTombActionState(ghost, 2);
    }
    return 0;
}

s32 WaitForTombTimeoutDialogue(SceneTomb* self) {
    if (IsMinigameDialogueIdle()) {
        EnterTombState(self, 6);
    }
    return 0;
}

s32 WaitForTombSuccessDialogue(SceneTomb* self) {
    if (IsMinigameDialogueIdle()) {
        EnterTombState(self, 9);
    }
    return 0;
}

s32 WaitForTombSuccessEffects(SceneTomb* self) {
#ifdef AWL_HOST
    if (self->wait->IsIdle()) {
#else
    if (Field<MiniCommon*>(self, 0x38)->state == 0) {
#endif
        EnterTombState(self, 5);
    }
    return 0;
}

s32 EnterBoardSceneState(BoardSceneState* self, s32 state) {
    return self->Enter(state);
}

s32 UpdateBoardPause(BoardSceneState* self) {
    if (padCopyStatus.pressed & 0x1000) {
        self->Enter(2);
    }
    return 0;
}

#ifdef AWL_HOST
void PauseBoardGame(SceneBoard* self) {
    self->resume = self->previous;
    PlaySoundEffect(gSoundManager, 0xFC, NULL);
    SoundVoice* song = FindNextSongSequence(gSoundManager->voices, 0x13, NULL);
    if (song) sndSeqPause(song->handle);
    SoundVoice* effect = FindNextSoundEffectVoice(gSoundManager->voices, 0xC8, NULL);
    if (effect) ReleaseSoundEffectVoice(effect);
    EnterBoardDisplayState(self->display, 1);
    EnterBoardPlayerState(self->first, 1);
    EnterBoardPlayerState(self->second, 1);
}

void StartBoardTutorial(SceneBoard* self) {
    ResetBoardGame(self->game);
    ResetBoardDisplay(self->display);
    EnterBoardControlState(self->tutorial, 1);
}
#endif

void ResumeBoardGame(BoardSceneState* self) {
    BoardCursorPosition cursor;
#ifdef AWL_HOST
    SoundVoice* sequence = FindNextSongSequence(gSoundManager->voices, 0x13, NULL);
    if (sequence) sndSeqContinue(sequence->handle);
#else
    SequenceVoice* sequence = FindNextSongSequence(Field<SoundControl*>(gSoundManager, 0x54), 0x13, NULL);
    sndSeqContinue(Field<u32>(sequence, 0x18));
#endif
    EnterBoardDisplayState(gBoardConsole, 2);
    GetBoardCursorPosition(gBoardConsole, &cursor);
    switch (self->resume) {
    case 9:
        self->Enter(9);
        break;
    case 10:
        self->Enter(10);
        break;
    }
    SetBoardCursorPosition(gBoardConsole, &cursor);
    EnterBoardPlayerState(self->first, 0);
    EnterBoardPlayerState(self->second, 0);
}

s32 UpdateBoardTutorial(BoardSceneState* self) {
    if (self->tutorial->state == 0) {
        self->Enter(7);
    }
    return 0;
}

s32 UpdateBoardTutorialIntro(BoardSceneState* self) {
    if (IsMinigameDialogueIdle()) {
        self->Enter(5);
    }
    return 0;
}

s32 HandleBoardTutorialRepeat(BoardSceneState* self) {
    switch (self->step) {
    case 0:
        if (IsMinigameDialogueIdle()) {
            switch (GetMinigameDialogueChoice()) {
            case 0:
                if (self->playerFirst) {
                    TryOpenMinigameDialogue(0x19, 0x17);
                } else {
                    TryOpenMinigameDialogue(0x19, 0x16);
                }
                ++self->step;
                break;
            case 1:
                if (self->playerFirst) {
                    EnterBoardPlayerState(self->second, 0);
                } else {
                    EnterBoardPlayerState(self->first, 0);
                }
                self->Enter(8);
                break;
            }
        }
        break;
    case 1:
        if (IsMinigameDialogueIdle()) {
            self->Enter(5);
        }
        break;
    }
    return 0;
}

s32 HandleBoardTutorialChoice(BoardSceneState* self) {
    if (IsMinigameDialogueIdle()) {
        switch (GetMinigameDialogueChoice()) {
        case 0:
            self->Enter(6);
            break;
        case 1:
            self->Enter(8);
            break;
        }
    }
    return 0;
}

s32 ExitBoardAfterResults(BoardSceneState* self) {
    self->Enter(4);
    return 0;
}
}
