#include "game/Agc.h"
#include "game/Field.h"
#include "game/Motion.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/MiniStates8036F410.h"
#include "wlp0/states/ObjectSyoDrink.h"
#include "wlp0/states/ObjectSyoMini.h"
#include "wlp0/states/SceneDrink.h"

struct Task;
struct GplInstance;
struct MiniFace;

struct BoardSnapshot {
    bool player;
    u32 firstScore, secondScore;
    u32 edges[111];
    u32 triangles[66];
};

struct BoardHistory {
    BoardSnapshot* stack;
    s32 size;
};

struct WaitTask : MiniCommon {
    u32 duration;
};

struct DrinkScore {
    u32 stage, total, progress, recent, won;
    u32 reserved[2];
    u32 lastDrink, effectDelay;
};

struct DrinkRound : SceneDrink {
    s32 step, opponent;
    ObjectSyoDrink* actors[2];
    void* host;
    Task* extra;
    Task* room;
    MiniCommon* timer;
    WaitTask* wait;
    Task* overlay;
    Task* camera;
    DrinkScore scores[2];
    u32 seconds, rate, count, previous, now;
    u32 elapsed, sinceDrink, interval, delta;
    u8 variant, mode;
};

struct MiniPlayer : ObjectSyoMini {
    s32 action, previous;
    u8 model[0x10C - 0xC8];
    u8 motion[0x1DC - 0x10C];
    u8 expression[0x22C - 0x1DC];
};

struct MiniOpponent : MiniStates8036F410 {
    s32 action, previous, expression, index;
    u8 costume[0x114 - 0xD0];
    u8 motion[0x1E4 - 0x114];
    u8 face[0x38];
};

struct DrinkAction : ObjectSyoDrink {
    s32 savedAction, previous, expression, index;
    u8 fieldsD0[0x118 - 0xD0];
    u8 motion[0x1E8 - 0x118];
    u8 fields1E8[0x22C - 0x1E8];
    u32 frame, stage;
    f32 angle, step;
    u32 ticks, pause;
};

extern "C" {
void TryOpenMinigameDialogue(s32, s32);
s32 EnterMinigameWaitState(MiniCommon*, s32);
void StartDrinkOpponent(DrinkRound*, u8, u8);
s32 EnterMinigameTimerState(MiniCommon*, s32);
void SetDrinkPlayerExpression(ObjectSyoDrink*, s32);
s32 EnterDrinkPlayerState(ObjectSyoDrink*, s32);
void SetCharacterFaceExpression(void*, s32);
void AdvanceCharacterFaceAnimation(void*);
void SetMotionSequenceWithObject(void*, const MotionStep*, GplInstance*);
void UpdateMotionSequence(void*);
void RestartMotionSequence(void*);
void ConstructAgcGroup(AgcGroup*, AgcAnimation&, u32);
extern u32 lbl_1_bss_0;
extern const MotionStep* drinkMotionSequences[4];

void GetMinigameAgcGroup(AgcGroup* group, AgcAnimation& animation, u32 index) {
    ConstructAgcGroup(group, animation, index);
}

void FreeBoardHistoryStack(BoardHistory* history) {
    delete[] history->stack;
    history->stack = NULL;
}

u32 StartDrinkRound(DrinkRound* round) {
    round->step = 0;
    round->scores[0].effectDelay = 20;
    round->scores[1].effectDelay = 20;
    EnterMinigameTimerState(round->timer, 2);
    Field<bool>(round->timer, 0x51) = false;
    EnterDrinkPlayerState(round->actors[0], 4);
    EnterDrinkPlayerState(round->actors[1], 4);
    StartDrinkOpponent(round, round->variant, round->mode);
    MiniCommon* timer = round->timer;
    u32 millis = (u32)Field<f32>(timer, 0x68);
    u32 elapsed = millis + Field<u32>(timer, 0x64) * 100;
    lbl_1_bss_0 = elapsed;
    round->scores[1].lastDrink = elapsed;
    round->scores[0].lastDrink = elapsed;
    return millis;
}

void BeginDrinkResultsDelay(DrinkRound* round) {
    WaitTask* wait = round->wait;
    wait->duration = 500;
    EnterMinigameWaitState(wait, 1);
    SetDrinkPlayerExpression(round->actors[0], 2);
    SetDrinkPlayerExpression(round->actors[1], 2);
}

void BeginDrinkResults(DrinkRound* round) {
    EnterMinigameTimerState(round->timer, 0);
    Field<bool>(round->timer, 0x50) = false;
    EnterDrinkPlayerState(round->actors[0], 5);
    EnterDrinkPlayerState(round->actors[1], 5);
    TryOpenMinigameDialogue(0xF, 0x18);
    SetDrinkPlayerExpression(round->actors[0], 2);
    SetDrinkPlayerExpression(round->actors[1], 2);
    round->step = 0;
}

MiniPlayer* PauseTombPlayer(MiniPlayer* player) {
    player->action = player->previous;
    player->previous = player->state;
    return player;
}

s32 UpdateTombPlayerReady(MiniPlayer* player, StateEvent*) {
    UpdateMotionSequence(player->motion);
    AdvanceCharacterFaceAnimation(player->expression);
    return 0;
}

s32 UpdateBoardPlayerDefaultAnimation(MiniOpponent* player, StateEvent*) {
    UpdateMotionSequence(player->motion);
    AdvanceCharacterFaceAnimation(player->face);
    return 0;
}

s32 UpdateBoardPlayerDialogueAnimation(MiniOpponent* player, StateEvent*) {
    UpdateMotionSequence(player->motion);
    AdvanceCharacterFaceAnimation(player->face);
    return 0;
}

DrinkAction* ResetDrinkPlayerAngleStep(DrinkAction* player, u32) {
    player->step = 0.0f;
    player->ticks = 0;
    return player;
}

void StartDrinkPlayerIdle(DrinkAction* player) {
    SetMotionSequenceWithObject(player->motion, drinkMotionSequences[0], Field<GplInstance*>(player, 0x220));
    RestartMotionSequence(player->motion);
    Field<s32>(player, 0xD0) = 0;
}

s32 UpdateDrinkPlayerIdle(DrinkAction* player, StateEvent*) {
    UpdateMotionSequence(player->motion);
    AdvanceCharacterFaceAnimation(&Field<MiniFace>(player, 0x1E8));
    return 0;
}

DrinkAction* PauseDrinkPlayer(DrinkAction* player) {
    player->savedAction = player->previous;
    player->previous = player->state;
    Field<s32>(player, 0xD0) = 1;
    return player;
}

DrinkAction* ResumeDrinkPlayer(DrinkAction* player) {
    player->previous = player->state;
    s32 action = player->savedAction;
    player->state = action;
    Field<s32>(player, 0xD0) = action;
    return player;
}

void StartDrinkPlayerHold(DrinkAction* player) {
    SetMotionSequenceWithObject(player->motion, drinkMotionSequences[1], Field<GplInstance*>(player, 0x220));
    Field<s32>(player, 0xD0) = 4;
}

static inline void StartReturn(DrinkAction* player, u32 action) {
    player->step = player->angle / 6.0f;
    player->ticks = 0;
    Field<s32>(player, 0xD0) = action;
    if (player->expression != 2) {
        player->expression = 2;
        SetCharacterFaceExpression(&Field<MiniFace>(player, 0x1E8), 0x12);
    }
}

void StartDrinkPlayerReturnToIdle(DrinkAction* player) {
    StartReturn(player, 5);
}

void StartDrinkPlayerReturnToHold(DrinkAction* player) {
    StartReturn(player, 7);
}

DrinkAction* StartDrinkPlayerFinalTilt(DrinkAction* player) {
    player->pause = 0;
    player->frame = 0;
    Field<s32>(player, 0xD0) = 6;
    return player;
}
}
