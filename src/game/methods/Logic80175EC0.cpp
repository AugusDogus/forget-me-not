#include "game/Directions.h"
#include "game/VectorMath.h"
#include "game/TextureBlocks.h"

struct TurnController {
    u32 field00;
    Vec target;
    Vec direction;
    f32 step;
};

static inline Vec ForwardXZ(const Vec* v) {
    Vec t = {v->x, 0.0f, v->z};
    return t;
}

static inline Vec EndXZ(const Vec* v) {
    Vec t = {v->x, 0.0f, v->z};
    return t;
}

static inline Vec StartXZ(const Vec* v) {
    Vec t = {v->x, 0.0f, v->z};
    return t;
}

extern "C" void BeginTurnTowardPoint(TurnController* self, const Vec* target, const Vec* position,
                            const Vec* direction) {
    Vec forward = ForwardXZ(direction);
    if (0.0f == PSVECMag(&forward)) {
        CopyVector(&forward, &unitZ);
    }
    PSVECNormalize(&forward, &self->direction);
    Vec end = EndXZ(target);
    Vec start = StartXZ(position);
    Vec delta;
    PSVECSubtract(&end, &start, &delta);
    if (0.0f == PSVECMag(&delta)) {
        self->step = 0.0f;
    } else {
        PSVECNormalize(&delta, &self->target);
        Vec cross;
        PSVECCrossProduct(&self->direction, &self->target, &cross);
        self->step = cross.y > 0.0f ? 5.6789f : -5.6789f;
    }
}
