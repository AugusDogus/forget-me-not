#include "dolphin/types.h"

extern "C" void SubtractVectors2D(const f32* lhs, const f32* rhs, f32* out) {
    f32 x = lhs[0] - rhs[0];
    f32 y = lhs[1] - rhs[1];
    out[0] = x;
    out[1] = y;
}
