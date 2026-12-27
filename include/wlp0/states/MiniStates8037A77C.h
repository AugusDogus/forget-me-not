#ifndef WLP0_STATES_MINISTATES8037A77C_H
#define WLP0_STATES_MINISTATES8037A77C_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Task.h"
struct MiniStates8037A77C : Task {
    s32 state;
#else
struct MiniStates8037A77C : StateObject<0x4C> {
#endif
    s32 fn_1_188F4();
    s32 fn_1_188F8(StateEvent*);
    s32 StartBoardTutorialScript();
    s32 fn_1_18958(StateEvent*);
    s32 OpenBoardTutorialDialogue();
    s32 AdvanceBoardTutorialDialogue(StateEvent*);
    s32 ShowBoardTutorialPlayerCursor();
    s32 UpdateBoardTutorialCursorDelay(StateEvent*);
    s32 MoveBoardTutorialCursorToEdge();
    s32 FinishBoardTutorialCursorMove(StateEvent*);
    s32 PlayBoardTutorialMove();
    s32 AdvanceBoardTutorialMove(StateEvent*);
    s32 StartBoardTutorialCellFlash();
    s32 AdvanceBoardTutorialCellFlashes(StateEvent*);
};

extern StateEntry<MiniStates8037A77C, 2> miniStates8037A77CTable[];

#ifdef AWL_HOST
struct BoardTutorial : MiniStates8037A77C {
    enum State { Idle, Start, Dialogue, ShowCursor, MoveCursor, PlayMove, FlashCell };
    enum { FinalDialogue = 8 };

    explicit BoardTutorial(bool first);
    virtual s32 BeginUpdate(u32);
    s32 move;
    u32 dialogue;
    s32 cell;
    u32 frames;
    bool moveAccepted, playerFirst;

    s32 Enter(State next) {
        state = next;
        return (this->*miniStates8037A77CTable[state].enter)();
    }
};
#endif

#endif
