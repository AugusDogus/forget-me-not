#ifndef WLP0_STATES_MINISTATES8037E2B8_H
#define WLP0_STATES_MINISTATES8037E2B8_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Task.h"
struct MiniStates8037E2B8 : StateObject<sizeof(Task)> {
#else
struct MiniStates8037E2B8 : StateObject<0x4C> {
#endif
    s32 fn_1_1A3B0();
    s32 fn_1_1A3B4(StateEvent*);
    s32 BeginOpponentBoardMoveSearch();
    s32 UpdateOpponentBoardMoveSearch(StateEvent*);
    s32 BeginOpponentBoardPairSearch();
    s32 UpdateOpponentBoardPairSearch(StateEvent*);
    s32 BeginOwnBoardMoveSearch();
    s32 UpdateOwnBoardMoveSearch(StateEvent*);
    s32 BeginOwnBoardPairSearch();
    s32 UpdateOwnBoardPairSearch(StateEvent*);
    s32 fn_1_1B4A4();
    s32 fn_1_1B4A8(StateEvent*);
    s32 fn_1_1B4B0();
    s32 fn_1_1B4B4(StateEvent*);
    s32 fn_1_1B4BC();
    s32 fn_1_1B4C0(StateEvent*);
    s32 BeginOpponentBoardEdgeScan();
    s32 ScanOpponentBoardEdges(StateEvent*);
    s32 fn_1_1B6CC();
    s32 fn_1_1B6D0(StateEvent*);
    s32 fn_1_1B4C8();
    s32 fn_1_1B4CC(StateEvent*);
    s32 fn_1_1B4D4();
    s32 fn_1_1B4D8(StateEvent*);
    s32 AdvanceBoardSearchPhase();
    s32 fn_1_1B828(StateEvent*);
};

extern StateEntry<MiniStates8037E2B8, 2> miniStates8037E2B8Table[];

#endif
