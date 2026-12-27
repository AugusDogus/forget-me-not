#ifndef WLP0_STATES_SCENEDRINK_H
#define WLP0_STATES_SCENEDRINK_H

#include "game/State.h"

struct SceneDrink : StateObject<0x18> {
    s32 InitializeDrinkRound();
    s32 UpdateDrinkIntro(StateEvent*);
    s32 PauseDrinkRound();
    s32 HandleDrinkPauseInput(StateEvent*);
    s32 ResumeDrinkRound();
    s32 UpdateDrinkRound(StateEvent*);
    s32 StartDrinkRound();
    s32 BeginDrinkResultsDelay();
    s32 PollDrinkResultsDelay(StateEvent*);
    s32 BeginDrinkResults();
    s32 UpdateDrinkResults(StateEvent*);
    s32 RecordDrinkWin();
    s32 ExitAfterDrinkWin(StateEvent*);
    s32 RecordDrinkLoss();
    s32 ExitAfterDrinkLoss(StateEvent*);
    s32 StartDrinkSceneFadeIn();
    s32 PollDrinkSceneFadeIn(StateEvent*);
    s32 StartDrinkSceneFadeOut();
    s32 FinishDrinkSceneExit(StateEvent*);
};

extern StateEntry<SceneDrink, 2> sceneDrinkTable[];

#endif
