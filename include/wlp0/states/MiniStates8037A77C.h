#ifndef WLP0_STATES_MINISTATES8037A77C_H
#define WLP0_STATES_MINISTATES8037A77C_H

#include "game/State.h"

struct MiniStates8037A77C : StateObject<0x4C> {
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

#endif
