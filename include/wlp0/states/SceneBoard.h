#ifndef WLP0_STATES_SCENEBOARD_H
#define WLP0_STATES_SCENEBOARD_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Scene.h"
struct Board;
struct BoardPlay;
struct MinigameView;
struct BoardOverlay;
struct MiniStates8036F410;
struct MiniStates8037A77C;

struct SceneBoard : Scene {
    SceneBoard();
    virtual ~SceneBoard();
    virtual s32 Leave();
    s32 Enter(s32 next);

    s32 state, previous, resume;
    s32 opponent, step, timer;
    BoardPlay* display;
    Board* game;
    MiniStates8037A77C* tutorial;
    Task* search;
    MiniStates8036F410* players[3];
    MiniStates8036F410* first;
    MiniStates8036F410* second;
    BoardOverlay* overlay;
    MinigameView* camera;
    bool playerFirst, musicReady, musicStarted;
#else
struct SceneBoard : StateObject<0x18> {
#endif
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

#ifdef AWL_HOST
inline s32 SceneBoard::Enter(s32 next) {
    state = next;
    s32 result = (this->*sceneBoardTable[state].enter)();
    previous = state;
    return result;
}
#endif

#endif
