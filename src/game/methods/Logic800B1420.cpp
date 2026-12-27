#include "game/FrameEvents.h"
#include "game/Horse.h"

extern "C" {
f64 cos(f64);

static inline f32 TargetSpeed(Horse* self, s32 input, f32 angle) {
    f32 scale = 100.0f;
    f32 target;
    if (input >= 0) {
        f64 turn = __fabs(f32(cos(angle / 2.0f)));
        f32 step = input * self->TopSpeed();
        f32 amount = step * scale;
        target = turn * (10.0f * (amount / 10000.0f) / 10.0f);
    } else {
        f32 step = input * self->TopSpeed();
        f32 amount = step * scale;
        target = 10.0f * amount / 100000.0f;
    }
    if (target < 0.1f) {
        target = 0.0f;
    }
    return target;
}

f32 CalculateHorseTargetSpeed(Horse* self, s32, s32 input, f32 angle) {
    return TargetSpeed(self, input, angle);
}

f32 SmoothHorseRidingSpeed(Horse* self, s32, s32 input, f32 current, f32 angle) {
    f32 target = TargetSpeed(self, input, angle);
    f32 speed = current + (target - current) / 10.0f;
    if (speed < 0.1f) {
        speed = 0.0f;
    }
    return speed;
}
}
