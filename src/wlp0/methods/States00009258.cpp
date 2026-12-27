#include "dolphin/mtx.h"
#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/State.h"
#include "game/Task.h"
#include "game/Texture.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/MiniStates8036F410.h"
#include "wlp0/states/ObjectSyoDrink.h"
#include "wlp0/states/ObjectSyoMini.h"
#include "wlp0/states/SceneDrink.h"

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"
typedef WaitTask DrinkWait;
typedef SceneDrink DrinkRoundState;
#else
struct DrinkTimer : MiniCommon {
    bool visible;
};

struct DrinkWait : MiniCommon {
    u32 duration;

    bool IsIdle() const { return state == 0; }
};

struct DrinkRoundState : SceneDrink {
    enum { Resume = 2, Start = 3, Results = 5, FadeOut = 9 };

    s32 step;
    s32 opponent;
    ObjectSyoDrink* player;
    ObjectSyoDrink* partner;
    ObjectSyoDrink* host;
    Task* extra;
    Task* room;
    DrinkTimer* timer;
    DrinkWait* wait;
};
#endif

extern "C" {
#ifdef AWL_HOST
bool TryOpenMinigameDialogue(u32, s32);
#else
s32 TryOpenMinigameDialogue(s32, s32);
#endif
s32 EnterMinigameWaitState(MiniCommon*, s32);
bool IsMinigameDialogueIdle();
#ifdef AWL_HOST
s32 EnterDrinkPlayerState(DrinkPlayer*, s32);
#else
s32 EnterDrinkPlayerState(ObjectSyoDrink*, s32);
#endif
extern u32 padCopyStatus[];

static inline s32 EnterDrinkState(SceneDrink* self, s32 state) {
    self->state = state;
    return (self->*sceneDrinkTable[self->state].enter)();
}

s32 EnterDrinkSceneState(SceneDrink* self, s32 state) {
    return EnterDrinkState(self, state);
}

static inline void StartDrinkWait(DrinkWait* wait, u32 millis) {
    wait->duration = millis;
    EnterMinigameWaitState(wait, 1);
}

static inline void OpenDrinkDialogue(s32 message) {
    TryOpenMinigameDialogue(message, 0x18);
}

s32 UpdateDrinkIntro(DrinkRoundState* self, StateEvent*) {
    switch (self->step) {
    case 0:
        ++self->step;
        break;
    case 1:
        OpenDrinkDialogue(0xB);
        ++self->step;
        break;
    case 2:
        if (IsMinigameDialogueIdle()) {
            OpenDrinkDialogue(0xC);
            ++self->step;
        }
        break;
    case 3:
        if (IsMinigameDialogueIdle()) {
            StartDrinkWait(self->wait, 1000);
            ++self->step;
        }
        break;
    case 4:
        if (self->wait->IsIdle()) {
            OpenDrinkDialogue(0xD);
            self->timer->visible = true;
            StartDrinkWait(self->wait, 2000);
            ++self->step;
        }
        break;
    case 5:
        if (self->wait->IsIdle()) {
            StartDrinkWait(self->wait, 1000);
            ++self->step;
        }
        break;
    case 6:
        if (self->wait->IsIdle() && IsMinigameDialogueIdle()) {
            OpenDrinkDialogue(0xE);
            EnterDrinkState(self, DrinkRoundState::Start);
        }
        break;
    }
    return 0;
}

s32 HandleDrinkPauseInput(DrinkRoundState* self, StateEvent*) {
    if (padCopyStatus[2] & 0x1000) {
#ifdef AWL_HOST
        EnterDrinkPlayerState(self->actors[0], 2);
        EnterDrinkPlayerState(self->actors[1], 2);
#else
        EnterDrinkPlayerState(self->player, 2);
        EnterDrinkPlayerState(self->partner, 2);
#endif
        EnterDrinkState(self, DrinkRoundState::Resume);
    }
    return 0;
}

s32 PollDrinkResultsDelay(DrinkRoundState* self, StateEvent*) {
    if (self->timer->state == 3) {
        EnterDrinkState(self, DrinkRoundState::Results);
    } else if (self->wait->IsIdle()) {
        EnterDrinkState(self, DrinkRoundState::Results);
    }
    return 0;
}

s32 ExitAfterDrinkWin(SceneDrink* self, StateEvent*) {
    EnterDrinkState(self, DrinkRoundState::FadeOut);
    return 0;
}

s32 ExitAfterDrinkLoss(SceneDrink* self, StateEvent*) {
    EnterDrinkState(self, DrinkRoundState::FadeOut);
    return 0;
}
}

#include "wlp0/MiniCostume.h"

#ifdef AWL_HOST
typedef ObjectSyoMini TombPlayer;
typedef MiniGhost TombGhost;
#else
struct TombPlayer : ObjectSyoMini {
    s32 resumeState;
    s32 previous;
    MiniCostume costume;
};

struct MiniBillboard {
    s32 mode;
    Vec position;
    Vec rotation;
    Vec scale;
    f32 bounds[4];
    GXColor color;
    GXTexObj texture;
    f32 uv[4];
};

struct TombGhost : MiniAction {
    s32 active;
    Vec position;
    u32 timer;
    MiniBillboard sprite;
    TexturePalette* palette;
    u8 alpha;
};

static inline DrawTask* DrawLink(void* object, s32 offset) {
    if (object) {
        object = &Field<DrawTask>(object, offset);
    }
    return static_cast<DrawTask*>(object);
}
#endif

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
extern TaskManager* gTasksAlias;

s32 EnterTombPlayerState(ObjectSyoMini* self, s32 state) {
    self->state = state;
    return (self->*objectSyoMiniTable0[self->state].enter)();
}

s32 UpdateTombPlayer(TombPlayer* self, StateEvent* event) {
    s32 result = (self->*objectSyoMiniTable0[self->state].handlers[0])(event);
#ifdef AWL_HOST
    gTasks->DrawQueue::Register(self, 0x2003);
#else
    RegisterDrawTask(*gTasksAlias, DrawLink(self, 0x88), 0x2003);
#endif
    RegisterActorShadowDraw(&self->costume);
    return result;
}

s32 EnterTombActionState(MiniAction* self, s32 state) {
    self->state = state;
    return (self->*objectSyoMiniTable1[self->state].enter)();
}

s32 UpdateTombGhost(TombGhost* self, StateEvent* event) {
    s32 result = (self->*objectSyoMiniTable1[self->state].handlers[0])(event);
    if (self->active) {
#ifdef AWL_HOST
        gTasks->DrawQueue::Register(self, 0x8001);
#else
        RegisterDrawTask(*gTasksAlias, DrawLink(self, 0x18), 0x8001);
#endif
    }
    return result;
}

s32 UpdateTombGhostFadeIn(TombGhost* self, StateEvent*) {
    if (self->timer >= 128) {
        self->state = 3;
        (self->*objectSyoMiniTable1[self->state].enter)();
    } else if (self->alpha < 253) {
        self->alpha += 2;
    } else {
        self->alpha = 255;
    }
    ++self->timer;
    return 0;
}

s32 UpdateTombGhostFadeOut(TombGhost* self, StateEvent*) {
    if (self->timer >= 128) {
        self->state = 0;
        (self->*objectSyoMiniTable1[self->state].enter)();
    } else if (self->alpha > 2) {
        self->alpha -= 2;
    } else {
        self->alpha = 0;
    }
    ++self->timer;
    return 0;
}

s32 EnterBoardPlayerState(MiniStates8036F410* self, s32 state) {
#ifdef AWL_HOST
    self->previous = self->state;
#else
    Field<s32>(self, 0xC4) = self->state;
#endif
    self->state = state;
    return (self->*miniStates8036F410Table[self->state].enter)();
}

s32 UpdateBoardPlayer(MiniStates8036F410* self, StateEvent* event) {
    s32 result = 0;
#ifdef AWL_HOST
    if (self->enabled) {
        result = (self->*miniStates8036F410Table[self->state].handlers[0])(event);
        gTasks->DrawQueue::Register(self, 0x2003);
    }
#else
    if (Field<bool>(self, 0x21C)) {
        result = (self->*miniStates8036F410Table[self->state].handlers[0])(event);
        RegisterDrawTask(*gTasksAlias, DrawLink(self, 0x88), 0x2003);
    }
#endif
    return result;
}

s32 UpdateDrinkPlayer(ObjectSyoDrink* self, StateEvent* event) {
    s32 result = (self->*objectSyoDrinkTable0[self->state].handlers[0])(event);
#ifdef AWL_HOST
    gTasks->DrawQueue::Register(self, 0x2003);
#else
    RegisterDrawTask(*gTasksAlias, DrawLink(self, 0x88), 0x2003);
#endif
    return result;
}
}
