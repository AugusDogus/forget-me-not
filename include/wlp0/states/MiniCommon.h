#ifndef WLP0_STATES_MINICOMMON_H
#define WLP0_STATES_MINICOMMON_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Task.h"
struct MiniCommon : Task {
    s32 state;
#else
struct MiniCommon : StateObject<0x4C> {
#endif
    s32 ResetMinigameTimer();
    s32 IgnoreIdleMinigameTimerEvent(StateEvent*);
    s32 PauseMinigameTimer();
    s32 IgnorePausedMinigameTimerEvent(StateEvent*);
    s32 StartMinigameTimer();
    s32 UpdateMinigameTimer(StateEvent*);
    s32 FinishMinigameTimer();
    s32 IgnoreFinishedMinigameTimerEvent(StateEvent*);
    s32 ResetMinigameWaitTimer();
    s32 IgnoreIdleMinigameWaitEvent(StateEvent*);
    s32 StartMinigameWait();
    s32 UpdateMinigameWait(StateEvent*);
    s32 fn_1_180C();
    s32 fn_1_1810();
    s32 fn_1_1818();
    s32 fn_1_181C();
};

extern StateEntry<MiniCommon, 2> miniCommonTable0[];
extern StateEntry<MiniCommon, 2> miniCommonTable1[];

#endif
