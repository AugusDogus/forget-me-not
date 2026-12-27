#ifndef WLP0_STATES_SCENETOMB_H
#define WLP0_STATES_SCENETOMB_H

#include "game/State.h"

struct SceneTomb : StateObject<0x18> {
    s32 BeginTombIntro();
    s32 WaitForTombIntro(StateEvent*);
    s32 PauseTombGame();
    s32 HandleTombPauseInput(StateEvent*);
    s32 ResumeTombGame();
    s32 UpdateTombResume(StateEvent*);
    s32 BeginTombGameplay();
    s32 UpdateTombGameplay(StateEvent*);
    s32 ShowTombScoreDialogue();
    s32 WaitForTombScoreDialogue(StateEvent*);
    s32 StartTombSuccessAction();
    s32 UpdateTombSuccessAction(StateEvent*);
    s32 StartTombTimeoutAction();
    s32 UpdateTombTimeoutAction(StateEvent*);
    s32 ShowTombTimeoutDialogue();
    s32 WaitForTombTimeoutDialogue(StateEvent*);
    s32 ShowTombSuccessDialogue();
    s32 WaitForTombSuccessDialogue(StateEvent*);
    s32 StartTombSuccessEffects();
    s32 WaitForTombSuccessEffects(StateEvent*);
    s32 StartTombFadeIn();
    s32 WaitForTombFadeIn(StateEvent*);
    s32 StartTombFadeOut();
    s32 FinishTombFadeOut(StateEvent*);
};

extern StateEntry<SceneTomb, 2> sceneTombTable[];

#endif
