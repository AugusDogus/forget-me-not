#ifndef GAME_STATES_STATES8008BFF0_H
#define GAME_STATES_STATES8008BFF0_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct States8008BFF0 : FieldActor80 {
#else
struct States8008BFF0 : StateObject<0xD0> {
#endif
    s32 fn_8008B874();
    s32 fn_8008B878(StateEvent*);
    s32 fn_8008B880(StateEvent*);
    s32 fn_8008B888(StateEvent*);
    s32 BeginLivestockTransferCheck(StateEvent*);
    s32 HandleLivestockCheckSignal(StateEvent*);
    s32 OpenLivestockTransferPrompt();
    s32 fn_8008B91C(StateEvent*);
    s32 ResolveLivestockTransferPrompt(StateEvent*);
    s32 fn_8008B9B8(StateEvent*);
    s32 RejectLivestockTransferEvent(StateEvent*);
    s32 StartLivestockTransferFadeOut();
    s32 fn_8008BA6C(StateEvent*);
    s32 PollLivestockTransferFadeOut(StateEvent*);
    s32 fn_8008BADC(StateEvent*);
    s32 PlayLivestockTransferSound();
    s32 fn_8008BB28(StateEvent*);
    s32 PollLivestockSoundDelay(StateEvent*);
    s32 fn_8008BB98(StateEvent*);
    s32 RelocateBarnLivestock();
    s32 fn_8008BDD4(StateEvent*);
    s32 PollLivestockTransferFadeIn(StateEvent*);
    s32 fn_8008BE44(StateEvent*);
    s32 fn_8008BE4C();
    s32 fn_8008BE50(StateEvent*);
    s32 fn_8008BE58(StateEvent*);
    s32 FinishLivestockTransfer(StateEvent*);
};

extern StateEntry<States8008BFF0, 5> states8008BFF0Table[];

#endif
