#include "game/FrameEvents.h"
#include "game/Horse.h"

extern "C" {
extern f32 lbl_8034712C;
extern f32 lbl_80347130;

static inline s32 Health(Horse* self) {
    return s32(self->health.value * lbl_80347130);
}

static inline s32 Training(Horse* self) {
    return s32(self->training.value * lbl_8034712C);
}

static inline f32 MotionCost(Horse* self, s32 training, s32 health, f32 magnitude) {
    f32 rate = 10.0f * (magnitude / self->TopSpeed());
    return (1.6f - health / 10000) * (rate * (1.0f - training / 20000));
}

void DrainHorseRidingEnergy(Horse* self, f32 speed) {
    f64 absolute = __fabs(speed);
    f32 magnitude = absolute;
    f32 fatigue = self->energy.Empty() ? 1.5f : 1.0f;
    f32 chapter = gClock->Chapter() == 5 ? 2.0f : 1.0f;
    f32 cost = MotionCost(self, Training(self), Health(self), magnitude);
    self->energy.Subtract(chapter * (fatigue * cost));
}
}
