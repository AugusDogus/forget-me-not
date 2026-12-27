#include "common.h"
#include "math.h"

static inline f32 splArcLengthPolynomial(const f32 coeffs[5], f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 t4 = t3 * t;
    f32 result = (coeffs[0] * t4) + (coeffs[1] * t3) + (coeffs[2] * t2) +
                 (coeffs[3] * t) + coeffs[4];

    if ((result < 0.0F) && (result > -0.001F)) {
        result = 0.0F;
    }

    return sqrtf(result);
}

f32 splArcLength(const f32 coeffs[5], f32 start, f32 end)
{
    f32 dx = (end - start) / 8.0F;
    f32 sum = 0.0F;
    f32 t = start + dx;
    s32 i;

    for (i = 2; i <= 8; ++i) {
        if (!(i & 1)) {
            sum += 4.0F * splArcLengthPolynomial(coeffs, t);
        } else {
            sum += 2.0F * splArcLengthPolynomial(coeffs, t);
        }
        t += dx;
    }
    return dx * (sum + splArcLengthPolynomial(coeffs, start) +
                 splArcLengthPolynomial(coeffs, end)) / 3.0F;
}

