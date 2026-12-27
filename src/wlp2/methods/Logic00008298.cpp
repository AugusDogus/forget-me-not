#include "game/Directions.h"

struct RoomOscillation {
    Vec offset;
    Vec step;
    s32 duration;
    s32 remaining;
    s16 field20;
    s16 cycles;
    bool returning;
};

extern "C" s32 UpdateHybridPlantMotion(void*, RoomOscillation* motion) {
    if (motion->cycles <= 0) {
        return 1;
    }

    motion->offset.x += motion->step.x;
    motion->offset.y += motion->step.y;
    motion->offset.z += motion->step.z;
    --motion->remaining;
    if (motion->remaining <= 0) {
        if (motion->returning) {
            --motion->cycles;
            if (motion->cycles <= 0) {
                motion->offset = origin;
            }
            motion->remaining = motion->duration;
            motion->returning = false;
        } else {
            motion->step.x *= -1.0f;
            motion->step.y *= -1.0f;
            motion->step.z *= -1.0f;
            motion->remaining = motion->duration;
            motion->returning = true;
        }
    }
    return 0;
}
