#ifndef GAME_STATES_STATES8008A3D8_H
#define GAME_STATES_STATES8008A3D8_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct States8008A3D8 : FieldActor<78> {
#else
struct States8008A3D8 : StateObject<0xD0> {
#endif
    s32 SyncPetFoodAvailability();
    s32 fn_8008A014(StateEvent*);
    s32 fn_8008A00C(StateEvent*);
    s32 fn_8008A01C(StateEvent*);
    s32 HandlePetFoodInteraction(StateEvent*);
    s32 fn_8008A024();
    s32 fn_8008A030(StateEvent*);
    s32 fn_8008A028(StateEvent*);
    s32 fn_8008A038(StateEvent*);
    s32 HandlePetFoodDialogueRequest(StateEvent*);
    s32 OpenPetFoodDialogue();
    s32 WaitForPetFoodDialogue(StateEvent*);
    s32 fn_8008A094(StateEvent*);
    s32 fn_8008A0F8(StateEvent*);
    s32 fn_8008A244(StateEvent*);
    s32 fn_8008A100();
    s32 fn_8008A10C(StateEvent*);
    s32 fn_8008A104(StateEvent*);
    s32 NotifyPetFoodInteractionComplete(StateEvent*);
    s32 MarkPetFoodAvailable();
    s32 fn_8008A208(StateEvent*);
    s32 fn_8008A200(StateEvent*);
    s32 fn_8008A210(StateEvent*);
    s32 FinishPetFoodChange(StateEvent*);
    s32 ClearPetFoodAvailability();
    s32 fn_8008A234(StateEvent*);
    s32 fn_8008A22C(StateEvent*);
    s32 fn_8008A23C(StateEvent*);
};

extern StateEntry<States8008A3D8, 5> states8008A3D8Table[];

#endif
