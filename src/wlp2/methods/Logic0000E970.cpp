#include "dolphin/types.h"

extern "C" {
extern f32 lbl_3_data_44FC;
extern f32 lbl_3_data_4500;
extern f32 floatNaN; // NaN
extern f32 floatInfinity; // Infinity
u32 RollHybridPercent();
}

static inline f64 HybridSquareRoot(f64 value) {
    if (value > 0.0) {
        f64 x = __frsqrte(value);
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        return value * x;
    }
    if (0.0 == value) {
        return 0.0;
    }
    if (value) {
        return floatNaN;
    }
    return floatInfinity;
}

extern "C" bool RollSquareRootHybridRule(u32 quality, u32 points) {
    f32 base;
    f32 coefficient = lbl_3_data_44FC;
    base = static_cast<f32>(points / 100000) - lbl_3_data_4500;
    f32 factor = coefficient * static_cast<f32>(HybridSquareRoot(quality));
    s32 chance = base * (-1.0f * factor);
    if (chance < 0) {
        chance = 0;
    } else if (chance > 100) {
        chance = 100;
    }
    return RollHybridPercent() <= static_cast<u32>(chance);
}
