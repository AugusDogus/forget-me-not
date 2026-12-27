#ifndef WLP0_STATES_MINISTATES8036F410_H
#define WLP0_STATES_MINISTATES8036F410_H

#include "game/State.h"

struct MiniStates8036F410 : StateObject<0xBC> {
    s32 StartBoardPlayerDefaultMotion();
    s32 UpdateBoardPlayerDefaultAnimation(StateEvent*);
    s32 SaveBoardPlayerStateForPause();
    s32 fn_1_E3E4(StateEvent*);
    s32 fn_1_E3EC();
    s32 fn_1_E3F0(StateEvent*);
    s32 StartBoardPlayerDialogueMotion();
    s32 UpdateBoardPlayerDialogueAnimation(StateEvent*);
};

extern StateEntry<MiniStates8036F410, 2> miniStates8036F410Table[];

#endif
