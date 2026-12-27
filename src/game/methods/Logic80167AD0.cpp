#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/states/SimpleMotionStates.h"

struct TimedMotionStates : SimpleMotionStates {
    s32 previous;
    u8 pad15C[12];
    u32 elapsed;
    u32 delay;
    bool field170;
    bool field171;
    GameTime end;
    bool field17C;

    Vec Position() const {
        return Field<Vec>(this, 0x100);
    }
};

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
    self->end = *gClock;
    self->end.AddMinutes(minimum + NextRandom() % (maximum - minimum + 1));
    self->previous = self->state;
    self->state = state;
    self->field171 = false;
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
extern void* gSaveGame;
extern void* gRuntimeState;
u8 IsDogWithinActiveHours(TimedMotionStates*);
u8 IsBadWeatherForDog(TimedMotionStates*);
u8 IsWithinActorPathRadius(void*, Vec, Vec, f32);
u8 IsActorPathBearingInRange(void*, Vec, Vec, s32, s32);
u8 CheckDogActorReactions(TimedMotionStates*);

u8 TryStartDogReaction(TimedMotionStates* self) {
    if (!self->field17C) {
        Vec current = self->Position();
        Vec target = dogMotionLocations[1].position;
        if ((!IsDogWithinActiveHours(self) || IsBadWeatherForDog(self) == 1) &&
            IsWithinActorPathRadius(self->data + 0xFC, target, current, 5.0f) == 1 &&
            !IsActorPathBearingInRange(self->data + 0xFC, target, current, 90, 270)) {
            Begin(self, 34, 20, 20);
            return 1;
        }
        if (Field<u8>(gSaveGame, 0x299AA) == 1 && !Field<u8>(gRuntimeState, 0x3F5)) {
            target.x = dogMotionLocations[0].position.x;
            target.y = dogMotionLocations[0].position.y;
            target.z = dogMotionLocations[0].position.z;
            if (!self->field170 && self->delay <= self->elapsed &&
                IsWithinActorPathRadius(self->data + 0xFC, target, current, 5.0f) == 1 &&
                !IsActorPathBearingInRange(self->data + 0xFC, target, current, 20, 160)) {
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
}
