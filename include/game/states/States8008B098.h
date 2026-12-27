#ifndef GAME_STATES_STATES8008B098_H
#define GAME_STATES_STATES8008B098_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct States8008B098 : FieldActor<79> {
#else
struct States8008B098 : StateObject<0xD0> {
#endif
    s32 fn_8008ACBC();
    s32 fn_8008ACC8(StateEvent*);
    s32 fn_8008ACC0(StateEvent*);
    s32 fn_8008ACD0(StateEvent*);
    s32 HandleCalfAreaInteraction(StateEvent*);
    s32 fn_8008ACD8();
    s32 fn_8008ACE4(StateEvent*);
    s32 fn_8008ACDC(StateEvent*);
    s32 fn_8008ACEC(StateEvent*);
    s32 AwaitCalfFeedDialogueTrigger(StateEvent*);
    s32 OpenCalfFeedDialogue();
    s32 AwaitCalfFeedDialogue(StateEvent*);
    s32 fn_8008ADB4(StateEvent*);
    s32 fn_8008AE18(StateEvent*);
    s32 fn_8008AF38(StateEvent*);
    s32 fn_8008AE20();
    s32 fn_8008AE2C(StateEvent*);
    s32 fn_8008AE24(StateEvent*);
    s32 NotifyCalfFeedDialogueEnd(StateEvent*);
    s32 QueueCalfFeed();
    s32 fn_8008AF28(StateEvent*);
    s32 fn_8008AF20(StateEvent*);
    s32 fn_8008AF30(StateEvent*);
    s32 FinishCalfFeedPlacement(StateEvent*);
};

extern StateEntry<States8008B098, 5> states8008B098Table[];

#endif
