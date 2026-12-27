#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/MiniStates8037A77C.h"
#include "wlp0/BoardSearch.h"

struct BoardTutorial : MiniStates8037A77C {
    enum State { Idle, Start, Dialogue, ShowCursor, MoveCursor, PlayMove, FlashCell };
    enum { FinalDialogue = 8 };

    s32 move;
    u32 dialogue;
    s32 cell;
    u32 frames;
    bool moveAccepted;

    s32 Enter(State next) {
        state = next;
        return (this->*miniStates8037A77CTable[state].enter)();
    }
};

extern "C" {
bool IsMinigameDialogueIdle();
bool IsMinigameDialoguePaused();
extern void* gBoardConsole;

s32 EnterBoardControlState(MiniStates8037A77C* self, s32 state) {
    self->state = state;
    return (self->*miniStates8037A77CTable[self->state].enter)();
}

s32 UpdateBoardControl(MiniStates8037A77C* self, StateEvent* event) {
    return (self->*miniStates8037A77CTable[self->state].handlers[0])(event);
}

s32 StartBoardTutorialScript(BoardTutorial* self) {
    self->move = 0;
    self->dialogue = 0;
    self->cell = 0;
    self->moveAccepted = true;
    return self->Enter(BoardTutorial::Dialogue);
}

static inline void ShowTutorialMove(BoardTutorial* self, s32 move) {
    self->move = move;
    self->Enter(BoardTutorial::ShowCursor);
}

static inline void FlashTutorialCell(BoardTutorial* self, s32 cell) {
    self->cell = cell;
    self->Enter(BoardTutorial::FlashCell);
}

static inline void AdvanceTutorialStep(BoardTutorial* self) {
    switch (self->dialogue) {
    case 0:
        ShowTutorialMove(self, 0);
        break;
    case 1:
        self->move = 4;
        Field<bool>(gBoardConsole, 0x72) = true;
        self->Enter(BoardTutorial::ShowCursor);
        break;
    case 2:
        self->Enter(BoardTutorial::PlayMove);
        break;
    case 3:
        ShowTutorialMove(self, 5);
        break;
    case 4:
        ShowTutorialMove(self, 6);
        break;
    case 5:
        FlashTutorialCell(self, 0);
        break;
    case 6:
        ShowTutorialMove(self, 0xF);
        break;
    case 7:
        FlashTutorialCell(self, 1);
        break;
    case BoardTutorial::FinalDialogue:
        Field<bool>(gBoardConsole, 0x72) = false;
        self->Enter(BoardTutorial::Idle);
        break;
    }
}

s32 AdvanceBoardTutorialDialogue(BoardTutorial* self, StateEvent*) {
    if (self->dialogue < BoardTutorial::FinalDialogue) {
        if (IsMinigameDialoguePaused()) {
            AdvanceTutorialStep(self);
        }
    } else if (IsMinigameDialogueIdle()) {
        AdvanceTutorialStep(self);
    }
    return 0;
}

s32 UpdateBoardTutorialCursorDelay(BoardTutorial* self, StateEvent*) {
    u32 frames = self->frames;
    if (frames > 15) {
        self->Enter(BoardTutorial::MoveCursor);
    } else {
        self->frames = frames + 1;
    }
    return 0;
}

s32 EnterBoardSearchState(BoardSearchState* self, s32 state) {
    self->previous = self->state;
    self->state = state;
    return (self->*miniStates8037E2B8Table[self->state].enter)();
}

s32 UpdateBoardTask(BoardSearchState* self, StateEvent* event) {
    return (self->*miniStates8037E2B8Table[self->state].handlers[0])(event);
}
}
