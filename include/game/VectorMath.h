#ifndef GAME_VECTOR_MATH_H
#define GAME_VECTOR_MATH_H

#include "dolphin/mtx.h"

#ifndef __MWERKS__
#include <math.h>
#endif

static inline void CopyVector(Vec* dst, const Vec* src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

// The Dolphin SDK rounds after three reciprocal square root refinements.
static inline f32 SquareRoot(f32 value) {
#ifdef __MWERKS__
    if (value > 0.0f) {
        f64 x = __frsqrte(value);
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        volatile f32 result = value * x;
        return result;
    }
    return value;
#else
    return sqrtf(value);
#endif
}

#endif
