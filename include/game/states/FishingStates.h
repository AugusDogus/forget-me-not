#ifndef GAME_STATES_FISHINGSTATES_H
#define GAME_STATES_FISHINGSTATES_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Task.h"
struct FishingData;

struct FishingStates : Task {
    FishingData* current;
#else
struct FishingStates : IndirectStateObject {
#endif
    s32 ResetFishingSession();
    s32 PollFishingSessionActivation();
    s32 fn_80174288();
    s32 StartFishingEntryFade();
    s32 PollFishingEntryFade();
    s32 PositionPlayerForFishingSession();
    s32 SpawnFishingSessionActor();
    s32 PollFishingActorFadeIn();
    s32 fn_801745E8();
    s32 fn_801745F0();
    s32 EnterActiveFishingSession();
    s32 ResumePlayerAfterFishingSetup();
    s32 fn_80174714();
    s32 fn_80174718();
    s32 fn_80174720();
    s32 StartFishingExitFade();
    s32 PollFishingExitFade();
    s32 fn_80174810();
    s32 CleanUpFishingSession();
    s32 ReturnFishingSessionToIdle();
    s32 fn_801749EC();
};

extern StateEntry<FishingStates, 3, s32 (FishingStates::*)(), s32 (FishingStates::*)()> fishingStatesTable[];

#endif
