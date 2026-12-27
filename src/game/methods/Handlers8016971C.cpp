#include "game/Field.h"

#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/ResidentSlots.h"
typedef MotionActor DogMotion;
#else
typedef u8 DogMotion;
#endif

extern "C" {
#ifdef AWL_HOST
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
void SelectNextDogMotion(MotionActor*);
u8 IsCurrentMotionFinished(const void*);
extern GameTime* gClockAlias;
#else
u8 IsGameTimeAtOrBefore(void*, s32);
void SelectNextDogMotion(void*);
u8 IsCurrentMotionFinished(s32);
extern s32 gClockAlias;
#endif

static inline s32 CheckWalkEnd(DogMotion* self) {
#ifdef AWL_HOST
    if (self->pose.arrived || IsGameTimeAtOrBefore(&self->time, gClockAlias)) {
#else
    if (Field<u8>(self, 0x138) != 0 || IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0) {
#endif
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 CheckDogWanderMotion1End(DogMotion* self) {
    return CheckWalkEnd(self);
}

s32 CheckDogWanderMotion7End(DogMotion* self) {
    return CheckWalkEnd(self);
}

s32 CheckDogWanderMotion8End(DogMotion* self) {
    return CheckWalkEnd(self);
}

s32 CheckDogRetreatEnd(DogMotion* self) {
    return CheckWalkEnd(self);
}

s32 CheckDogReactionRunEnd(DogMotion* self) {
    return CheckWalkEnd(self);
}

s32 TickDogMotion19Alt(DogMotion* self) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(Field<s32>(self, 0xC0) + 0x54) == 0) {
#endif
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}
}
