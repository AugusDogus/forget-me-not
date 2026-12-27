#ifndef GAME_STATES_STATES8008D5F8_H
#define GAME_STATES_STATES8008D5F8_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct States8008D5F8 : DoorActor {
#else
struct States8008D5F8 : StateObject<0xD4> {
#endif
    s32 fn_8008CC98();
    s32 fn_8008CCA4(StateEvent*);
    s32 fn_8008CC9C(StateEvent*);
    s32 fn_8008CCAC(StateEvent*);
    s32 HandleIdleDoorEvent(StateEvent*);
    s32 CheckDoorAccess();
    s32 fn_8008CCF8(StateEvent*);
    s32 fn_8008CCF0(StateEvent*);
    s32 fn_8008CD00(StateEvent*);
    s32 AdvanceDoorInteraction(StateEvent*);
    s32 ShowDoorAccessDialogue();
    s32 fn_8008CD7C(StateEvent*);
    s32 fn_8008CD74(StateEvent*);
    s32 FinishDoorAccessDialogue(StateEvent*);
    s32 IgnoreBusyDoorEvent(StateEvent*);
    s32 fn_8008CE6C();
    s32 fn_8008CE78(StateEvent*);
    s32 fn_8008CE70(StateEvent*);
    s32 fn_8008CE80(StateEvent*);
    s32 BeginDoorTransition();
    s32 RequestDoorDestination(StateEvent*);
    s32 fn_8008CF20(StateEvent*);
    s32 fn_8008D004(StateEvent*);
    s32 fn_8008D00C();
    s32 UpdateDoorSwing(StateEvent*);
    s32 fn_8008D010(StateEvent*);
    s32 fn_8008D204(StateEvent*);
};

extern StateEntry<States8008D5F8, 5> states8008D5F8Table[];

#endif
