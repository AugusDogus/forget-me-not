#ifndef GAME_STATES_STATES8008932C_H
#define GAME_STATES_STATES8008932C_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct States8008932C : FieldActor<77> {
#else
struct States8008932C : StateObject<0xD0> {
#endif
    s32 fn_80089460();
    s32 fn_8008946C(StateEvent*);
    s32 fn_80089464(StateEvent*);
    s32 fn_80089474(StateEvent*);
    s32 HandleWaterSourceInteraction(StateEvent*);
    s32 fn_8008947C();
    s32 fn_80089488(StateEvent*);
    s32 fn_80089480(StateEvent*);
    s32 fn_80089490(StateEvent*);
    s32 HandleWaterSourceCheckSignal(StateEvent*);
    s32 OpenWaterSourceDialogue();
    s32 PollWaterSourceDialogue(StateEvent*);
    s32 fn_800894D8(StateEvent*);
    s32 fn_8008953C(StateEvent*);
    s32 RejectWaterSourceEvent(StateEvent*);
    s32 fn_80089544();
    s32 fn_80089550(StateEvent*);
    s32 fn_80089548(StateEvent*);
    s32 FinishWaterSourceCheck(StateEvent*);
    s32 fn_80089630();
    s32 fn_8008963C(StateEvent*);
    s32 fn_80089634(StateEvent*);
    s32 fn_80089644(StateEvent*);
    s32 FinishWateringCanRefill(StateEvent*);
};

extern StateEntry<States8008932C, 5> states8008932CTable[];

#endif
