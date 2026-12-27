#include "game/Field.h"
#include "game/State.h"
#include "game/states/SimpleMotionStates.h"
#ifdef AWL_HOST
#include "game/Scene.h"
#endif

extern "C" {
u8 DoesDogMotionBlockReactions(void*);
u8 TryStartDogReaction(void*);
#ifndef AWL_HOST
extern void* gSceneController;
#endif

s32 EnterNextDogMotionState(SimpleMotionStates* self) {
    ++self->state;
    return (self->*simpleMotionStatesTable[self->state].enter)(0x16);
}

s32 TickDogActor(SimpleMotionStates* self, StateEvent* event) {
#ifdef AWL_HOST
    if (self->hidden || gSceneController->currentScene == 0x27) {
        return 0;
    }
    if (!DoesDogMotionBlockReactions(self) && self->pose.room == 1 && TryStartDogReaction(self)) {
#else
    if (Field<u8>(self, 0x150) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
        return 0;
    }
    if ((DoesDogMotionBlockReactions(self) == 0) && (Field<s32>(self, 0xFC) == 1) && (TryStartDogReaction(self) == 1)) {
#endif
        return 0;
    }
    return (self->*simpleMotionStatesTable[self->state].handlers[1])(event);
}

s32 EndDogActorUpdate(SimpleMotionStates* self, StateEvent* event) {
#ifdef AWL_HOST
    if (self->hidden || gSceneController->currentScene == 0x27) {
#else
    if (Field<u8>(self, 0x150) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
#endif
        return 0;
    }
    return (self->*simpleMotionStatesTable[self->state].handlers[2])(event);
}
}
