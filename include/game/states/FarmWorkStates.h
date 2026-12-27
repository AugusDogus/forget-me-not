#ifndef GAME_STATES_FARMWORKSTATES_H
#define GAME_STATES_FARMWORKSTATES_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/ResidentSlot.h"

struct FarmWorkStates : PositionedActor, Task {
    FarmWorkStates()
        : PositionedActor(0x42, 1, 0), model(NULL), mode(0), fishIndex(0), modelIndex(0),
          itemId(0x4F4), state(11) {}

    GplInstance* model;
    StoredResidentSlot actor;
    s32 mode;
    u32 fishIndex, modelIndex;
    s32 itemId, state;
#else
struct FarmWorkStates : StateObject<0x27C> {
#endif
    s32 EnterFishingActorIdleState();
    s32 fn_80170C88(StateEvent*);
    s32 fn_80170C90(StateEvent*);
    s32 fn_80170C98(StateEvent*);
    s32 HandleFishingBobberCommand(StateEvent*);
    s32 BeginFishingBobberCast();
    s32 UpdateFishingBobberCast(StateEvent*);
    s32 CheckFishingBobberLanding(StateEvent*);
    s32 fn_80170F40(StateEvent*);
    s32 BeginFishingBobberSettling();
    s32 UpdateFishingBobberSettling(StateEvent*);
    s32 CheckFishingBobberSettled(StateEvent*);
    s32 fn_8017108C(StateEvent*);
    s32 BeginFishingBobberDrift();
    s32 UpdateFishingBobberDrift(StateEvent*);
    s32 fn_80171234(StateEvent*);
    s32 fn_8017123C(StateEvent*);
    s32 BeginBobberNibble();
    s32 UpdateBobberNibble(StateEvent*);
    s32 CheckBobberNibbleFinished(StateEvent*);
    s32 fn_80171380(StateEvent*);
    s32 BeginBobberBite();
    s32 UpdateBobberBite(StateEvent*);
    s32 CheckBobberBiteFinished(StateEvent*);
    s32 fn_801715F8(StateEvent*);
    s32 BeginHookedFishMotion();
    s32 UpdateHookedFishMotion(StateEvent*);
    s32 fn_801718EC(StateEvent*);
    s32 fn_801718F4(StateEvent*);
    s32 BeginCaughtFishReturn();
    s32 UpdateCaughtFishReturn(StateEvent*);
    s32 fn_80171AA8(StateEvent*);
    s32 fn_80171AB0(StateEvent*);
    s32 BeginMissedFishBobberReturn();
    s32 UpdateMissedFishBobberReturn(StateEvent*);
    s32 fn_80171C64(StateEvent*);
    s32 fn_80171C6C(StateEvent*);
    s32 EnterFishingActorHiddenState();
    s32 fn_80171C80(StateEvent*);
    s32 fn_80171C88(StateEvent*);
    s32 fn_80171C90(StateEvent*);
};

extern StateEntry<FarmWorkStates, 5> farmWorkStatesTable[];

#endif
