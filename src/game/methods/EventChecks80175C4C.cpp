#include "game/MotionSequence.h"

extern "C" {
s32 GetFrameClockMilliseconds();

bool IsMotionSequenceComplete(MotionSequence* self) {
    u32 value;

    value = self->cycles;
    if (value != 0) {
        return value <= self->cycle;
    }
    if (self->until != 0) {
        return self->until <= GetFrameClockMilliseconds();
    }
    if (self->current->PlayMode() == MotionStep::Hold) {
        return 0U;
    }
    return self->finished;
}
}
