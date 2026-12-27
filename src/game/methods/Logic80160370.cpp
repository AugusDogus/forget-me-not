#include "dolphin/mtx.h"

extern "C" {
extern const f32 floatNaN[];
extern const f32 floatInfinity[];
}

// Double precision reciprocal square root refinement, as in the MSL math library.
static inline f64 DistanceRoot(f64 square) {
    if (square > 0.0) {
        f64 x = __frsqrte(square);
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        x = 0.5 * x * (3.0 - square * (x * x));
        return square * x;
    }
    if (square == 0.0)
        return 0.0;
    if (square)
        return floatNaN[0];
    return floatInfinity[0];
}

extern "C" bool IsWithinActorPathRadius(void*, Vec from, Vec to, f32 radius) {
    f32 distance = DistanceRoot(PSVECSquareDistance(&from, &to));
    return radius >= distance;
}
