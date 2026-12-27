#include "game/Field.h"
#include "game/State.h"
#include "game/states/FarmWorkStates.h"
#include "game/states/FishingStates.h"
#ifdef AWL_HOST
#include "game/FishingSession.h"
#include "game/ScreenEffect.h"
#endif

extern "C" {
#ifdef AWL_HOST
bool IsScreenFading(const ScreenFade*);
extern ScreenFade* gScreenEffectsAlias;
#else
u8 IsScreenFading(s32);
extern s32 gScreenEffectsAlias;
#endif

s32 TickFishingTask(FarmWorkStates* self, StateEvent* event) {
    return (self->*farmWorkStatesTable[self->state].handlers[1])(event);
}

s32 EndFishingTaskUpdate(FarmWorkStates* self, StateEvent* event) {
    return (self->*farmWorkStatesTable[self->state].handlers[2])(event);
}

s32 DispatchFishingBobberCommand(FarmWorkStates* self, StateEvent* event) {
    return (self->*farmWorkStatesTable[self->state].handlers[3])(event);
}

s32 BeginFishingSessionUpdate(FishingStates* self) {
    (self->*fishingStatesTable[self->current->state].handlers[0])();
    return 0;
}

s32 PollFishingSessionActivation(FishingStates* self) {
#ifdef AWL_HOST
    if (self->current->active) {
#else
    if (Field<u8>(Field<void*>(self, 0x4C), 0x14) != 0) {
#endif
        (self->*fishingStatesTable[self->current->state].handlers[1])();
        self->current->state = 1;
        (self->*fishingStatesTable[self->current->state].enter)();
    }
    return 1;
}

s32 PollFishingEntryFade(FishingStates* self) {
    if (IsScreenFading(gScreenEffectsAlias) == 0) {
        (self->*fishingStatesTable[self->current->state].handlers[1])();
        self->current->state = 2;
        (self->*fishingStatesTable[self->current->state].enter)();
    }
    return 1;
}

s32 PollFishingActorFadeIn(FishingStates* self) {
    if (IsScreenFading(gScreenEffectsAlias) == 0) {
        (self->*fishingStatesTable[self->current->state].handlers[1])();
        self->current->state = 3;
        (self->*fishingStatesTable[self->current->state].enter)();
    }
    return 1;
}

s32 EnterActiveFishingSession(FishingStates* self) {
    (self->*fishingStatesTable[self->current->state].handlers[1])();
    self->current->state = 4;
    (self->*fishingStatesTable[self->current->state].enter)();
    return 1;
}

s32 PollFishingExitFade(FishingStates* self) {
    if (IsScreenFading(gScreenEffectsAlias) == 0) {
        (self->*fishingStatesTable[self->current->state].handlers[1])();
        self->current->state = 6;
        (self->*fishingStatesTable[self->current->state].enter)();
    }
    return 1;
}

s32 ReturnFishingSessionToIdle(FishingStates* self) {
    (self->*fishingStatesTable[self->current->state].handlers[1])();
    self->current->state = 0;
    (self->*fishingStatesTable[self->current->state].enter)();
    return 1;
}
}
