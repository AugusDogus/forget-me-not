#ifndef WLP0_STATES_SCENEBOARD_H
#define WLP0_STATES_SCENEBOARD_H

#include "game/State.h"

struct SceneBoard : StateObject<0x18> {
    s32 OfferBoardTutorial();
    s32 HandleBoardTutorialChoice(StateEvent*);
    s32 PauseBoardGame();
    s32 UpdateBoardPause(StateEvent*);
    s32 ResumeBoardGame();
    s32 fn_1_5160(StateEvent*);
    s32 BeginBoardFadeIn();
    s32 UpdateBoardFadeIn(StateEvent*);
    s32 BeginBoardFadeOut();
    s32 UpdateBoardFadeOut(StateEvent*);
    s32 StartBoardTutorial();
    s32 UpdateBoardTutorial(StateEvent*);
    s32 BeginBoardTutorialIntro();
    s32 UpdateBoardTutorialIntro(StateEvent*);
    s32 AskToRepeatBoardTutorial();
    s32 HandleBoardTutorialRepeat(StateEvent*);
    s32 BeginBoardMatchIntro();
    s32 UpdateBoardMatchIntro(StateEvent*);
    s32 BeginRedBoardTurn();
    s32 UpdateRedBoardTurn(StateEvent*);
    s32 BeginBlueBoardTurn();
    s32 UpdateBlueBoardTurn(StateEvent*);
    s32 BeginBoardTimeout();
    s32 UpdateBoardTimeout(StateEvent*);
    s32 BeginFullBoardResults();
    s32 UpdateFullBoardResults(StateEvent*);
    s32 fn_1_6A6C();
    s32 ExitBoardAfterResults(StateEvent*);
};

extern StateEntry<SceneBoard, 2> sceneBoardTable[];

#endif
