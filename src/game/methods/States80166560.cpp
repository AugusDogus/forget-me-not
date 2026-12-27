#include "game/Field.h"
#include "game/State.h"
#include "game/states/SimpleMotionStates.h"

extern "C" {
u8 DoesDogMotionBlockReactions(void*);
u8 TryStartDogReaction(void*);
extern void* gSceneController;

s32 EnterNextDogMotionState(SimpleMotionStates* self) {
    ++self->state;
    return (self->*simpleMotionStatesTable[self->state].enter)(0x16);
}

s32 TickDogActor(SimpleMotionStates* self, StateEvent* event) {
    if (Field<u8>(self, 0x150) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
        return 0;
    }
    if ((DoesDogMotionBlockReactions(self) == 0) && (Field<s32>(self, 0xFC) == 1) && (TryStartDogReaction(self) == 1)) {
        return 0;
    }
    return (self->*simpleMotionStatesTable[self->state].handlers[1])(event);
}

s32 EndDogActorUpdate(SimpleMotionStates* self, StateEvent* event) {
    if (Field<u8>(self, 0x150) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
        return 0;
    }
    return (self->*simpleMotionStatesTable[self->state].handlers[2])(event);
}
}
