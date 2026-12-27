#include "dolphin/mtx.h"
#include "math_runtime.h"

#include <cmath>

namespace {
// vec.c uses one single-precision Newton step after frsqrte.
f32 inverseRoot(f32 square) {
    const auto estimate = __frsqrte(square);
    const auto squared = static_cast<f32>(estimate * estimate);
    return static_cast<f32>(estimate * 0.5) * std::fma(-square, squared, 3.0f);
}

f32 magnitude(f32 square) {
    return square == 0 ? square : square * inverseRoot(square);
}
} // namespace

void PSVECAdd(const Vec* a, const Vec* b, Vec* out) {
    *out = {a->x + b->x, a->y + b->y, a->z + b->z};
}

void PSVECSubtract(const Vec* a, const Vec* b, Vec* out) {
    *out = {a->x - b->x, a->y - b->y, a->z - b->z};
}

void PSVECScale(const Vec* v, Vec* out, f32 scale) {
    *out = {v->x * scale, v->y * scale, v->z * scale};
}

void PSVECCrossProduct(const Vec* a, const Vec* b, Vec* out) {
    *out = {std::fma(a->y, b->z, -a->z * b->y), -std::fma(a->x, b->z, -a->z * b->x),
            -std::fma(a->y, b->x, -a->x * b->y)};
}

f32 PSVECDotProduct(const Vec* a, const Vec* b) {
    return std::fma(a->x, b->x, a->y * b->y) + a->z * b->z;
}

f32 PSVECSquareMag(const Vec* v) {
    return std::fma(v->z, v->z, v->x * v->x) + v->y * v->y;
}

f32 PSVECMag(const Vec* v) {
    return magnitude(PSVECSquareMag(v));
}

void PSVECNormalize(const Vec* v, Vec* out) {
    PSVECScale(v, out, inverseRoot(PSVECSquareMag(v)));
}

f32 PSVECSquareDistance(const Vec* a, const Vec* b) {
    Vec diff;
    PSVECSubtract(a, b, &diff);
    return PSVECDotProduct(&diff, &diff);
}

f32 PSVECDistance(const Vec* a, const Vec* b) {
    return magnitude(PSVECSquareDistance(a, b));
}
