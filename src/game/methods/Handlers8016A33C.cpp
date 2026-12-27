#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/ResidentSlots.h"
#endif
#include "game/Field.h"
#include "game/State.h"

#ifdef AWL_HOST
typedef MotionPose ActorPath;
#else
struct ActorPath;
#endif

extern "C" {
bool AdvanceActorPath(ActorPath*, u8);
void BeginTimedDogMotion(SimpleMotion*, s32, u32, u32);
void SelectNextDogMotion(SimpleMotion*);
u8 IsCurrentMotionFinished(const void*);

s32 AdvanceDogRetreat(SimpleMotion* self, StateEvent*) {
#ifdef AWL_HOST
    if (AdvanceActorPath(&self->pose, 0)) {
#else
    if (AdvanceActorPath(&Field<ActorPath>(self, 0xFC), 0) == true) {
#endif
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}

s32 AdvanceDogReactionRun(SimpleMotion* self, StateEvent*) {
#ifdef AWL_HOST
    if (AdvanceActorPath(&self->pose, 0)) {
#else
    if (AdvanceActorPath(&Field<ActorPath>(self, 0xFC), 0) == true) {
#endif
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}

s32 FinishDogPlacement(SimpleMotion* self, StateEvent*) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54)) {
#endif
        return 0;
    }
    BeginTimedDogMotion(self, 2, 1, 2);
#ifdef AWL_HOST
    self->model->locked = false;
#else
    Field<bool>(self->model, 0x15C) = false;
#endif
    return 0;
}
}
