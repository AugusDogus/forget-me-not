#ifndef SYSDOLPHIN_BASELIB_PSMATH_H
#define SYSDOLPHIN_BASELIB_PSMATH_H

#include "common.h"

/* This build uses the double-precision MSL trigonometric functions. */
extern f64 __fabs(f64);
extern f64 __frsqrte(f64);
extern f64 atan2(f64 y, f64 x);
extern f64 sin(f64 x);
extern f64 cos(f64 x);

#define FLT_EPSILON 1.1920929e-07f
#define FLT_MIN 1.17549435e-38f
#define M_PI 3.14159265358979323846
#define M_PI_2 (M_PI / 2)

static inline f32 sinf(f32 x) { return (f32)sin(x); }
static inline f32 cosf(f32 x) { return (f32)cos(x); }
static inline f64 fabs(f64 x) { return __fabs(x); }
static inline f32 atan2f(f32 y, f32 x) { return (f32)atan2(y, x); }

static inline f32 ps_sqrtf(f32 x) {
    volatile f32 y;
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64) x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32) (x * guess);
        return y;
    }
    return x;
}

#endif
