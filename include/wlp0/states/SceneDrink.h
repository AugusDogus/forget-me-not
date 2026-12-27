#ifndef WLP0_STATES_SCENEDRINK_H
#define WLP0_STATES_SCENEDRINK_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Scene.h"

struct DrinkGuide;
struct DrinkPlayer;
struct EffectManager;
struct MinigameView;
struct MiniTask;
struct RoomObject;
struct RoomPieces;
struct TimerTask;
struct WaitTask;

struct SceneDrink : Scene {
    SceneDrink();
    virtual ~SceneDrink();
    virtual s32 Leave();

    enum { Resume = 2, Start = 3, Results = 5, FadeOut = 9 };
    struct Score {
        u32 stage, total, progress, recent, won;
        u32 lastDrink, effectDelay;
    };

    s32 state, step, opponent;
    DrinkPlayer* actors[2];
    DrinkGuide* host;
    RoomPieces* pieces;
    RoomObject* room;
    EffectManager* effects;
    TimerTask* timer;
    WaitTask* wait;
    MiniTask* overlay;
    MinigameView* camera;
    Score scores[2];
    u32 seconds, rate, count, previous, now;
    u32 elapsed, sinceDrink, interval, delta;
    u8 variant, mode;
    bool musicReady, musicStarted;
#else
struct SceneDrink : StateObject<0x18> {
#endif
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
