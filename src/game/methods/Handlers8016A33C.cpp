#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/State.h"

struct ActorPath;

extern "C" {
bool AdvanceActorPath(ActorPath*, u8);
void BeginTimedDogMotion(SimpleMotion*, s32, u32, u32);
void SelectNextDogMotion(SimpleMotion*);
u8 IsCurrentMotionFinished(const void*);

s32 AdvanceDogRetreat(SimpleMotion* self, StateEvent*) {
    if (AdvanceActorPath(&Field<ActorPath>(self, 0xFC), 0) == true) {
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}

s32 AdvanceDogReactionRun(SimpleMotion* self, StateEvent*) {
    if (AdvanceActorPath(&Field<ActorPath>(self, 0xFC), 0) == true) {
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}

s32 FinishDogPlacement(SimpleMotion* self, StateEvent*) {
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54)) {
        return 0;
    }
    BeginTimedDogMotion(self, 2, 1, 2);
    Field<bool>(self->model, 0x15C) = false;
    return 0;
}
}
