#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/states/SimpleMotionStates.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
typedef SimpleMotionStates TimedMotionStates;
#else
struct TimedMotionStates : SimpleMotionStates {
    s32 previous;
    u8 pad15C[12];
    u32 hours;
    u32 hourLimit;
    bool pending;
    bool flag;
    GameTime time;
    bool variant;

    Vec Position() const {
        return Field<Vec>(this, 0x100);
    }
};
#endif

extern "C" {

bool CanHideDog(TimedMotionStates* self) {
    bool allowed = true;
    for (int i = 0; i < 2; ++i) {
        s32 state = i == 0 ? self->state : self->previous;
        if (static_cast<u32>(state - 17) <= 1 || static_cast<u32>(state - 39) <= 2 ||
            static_cast<u32>(state - 27) <= 9 || state == 37) {
            allowed = false;
        }
    }
    return allowed;
}

static inline void Begin(TimedMotionStates* self, s32 state, u32 minimum, u32 maximum) {
    if (state == 43)
        return;
    self->time = *gClock;
    self->time.AddMinutes(minimum + NextRandom() % (maximum - minimum + 1));
    self->previous = self->state;
    self->state = state;
    self->flag = false;
    (self->*simpleMotionStatesTable[self->state].enter)(0x16);
}

void BeginTimedDogMotion(TimedMotionStates* self, s32 state, u32 minimum, u32 maximum) {
    Begin(self, state, minimum, maximum);
}

struct MotionLocation {
    s32 map;
    Vec position;
    u8 flags[8];
};

extern MotionLocation dogMotionLocations[];
#ifndef AWL_HOST
extern void* gSaveGame;
extern void* gRuntimeState;
#endif
u8 IsDogWithinActiveHours(TimedMotionStates*);
u8 IsBadWeatherForDog(TimedMotionStates*);
u8 IsWithinActorPathRadius(void*, Vec, Vec, f32);
u8 IsActorPathBearingInRange(void*, Vec, Vec, s32, s32);
u8 CheckDogActorReactions(TimedMotionStates*);

#ifdef AWL_HOST
#define DOG_PATH(actor) (&(actor)->pose)
#else
#define DOG_PATH(actor) ((actor)->data + 0xFC)
#endif

u8 TryStartDogReaction(TimedMotionStates* self) {
    if (!self->variant) {
#ifdef AWL_HOST
        Vec current = self->pose.position;
#else
        Vec current = self->Position();
#endif
        Vec target = dogMotionLocations[1].position;
        if ((!IsDogWithinActiveHours(self) || IsBadWeatherForDog(self) == 1) &&
            IsWithinActorPathRadius(DOG_PATH(self), target, current, 5.0f) == 1 &&
            !IsActorPathBearingInRange(DOG_PATH(self), target, current, 90, 270)) {
            Begin(self, 34, 20, 20);
            return 1;
        }
#ifdef AWL_HOST
        if (gSaveGame->petFoodAvailable && !gRuntimeState->field3F5) {
#else
        if (Field<u8>(gSaveGame, 0x299AA) == 1 && !Field<u8>(gRuntimeState, 0x3F5)) {
#endif
            target.x = dogMotionLocations[0].position.x;
            target.y = dogMotionLocations[0].position.y;
            target.z = dogMotionLocations[0].position.z;
            if (!self->pending && self->hourLimit <= self->hours &&
                IsWithinActorPathRadius(DOG_PATH(self), target, current, 5.0f) == 1 &&
                !IsActorPathBearingInRange(DOG_PATH(self), target, current, 20, 160)) {
                Begin(self, 5, 10, 10);
                return 1;
            }
        }
        if (!CheckDogActorReactions(self)) {
            return 1;
        }
    }
    return 0;
}
#undef DOG_PATH
}
