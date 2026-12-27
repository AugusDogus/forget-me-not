#include "game/Animation.h"

void MixLinear(const f32* a, const f32* b, f32* result, f32 t) {
    f32 u = 1.0f - t;
    for (int i = 0; i < 3; ++i) {
        result[i] = t * b[i] + u * a[i];
    }
}

// Adapted from the character pipeline's BezierVector in doshin-decomp.
// Tangents are offsets from the corresponding endpoint.
void MixBezier(const f32* from, const f32* to, const f32* outgoing, const f32* incoming,
               f32* value, f32 t) {
    f32 u = 1.0f - t;
    f32 square = t * t;
    u32 i;

    for (i = 0; i < 3; ++i) {
        f32 out = outgoing[i] + from[i];
        f32 in = incoming[i] + to[i];
        value[i] = u * ((3.0f * square * in) + (u * ((u * from[i]) + (3.0f * t * out))))
                 + (t * square * to[i]);
    }
}

void MixHermite(const f32* a, const f32* b, const f32* weights,
                const f32* out, const f32* in, f32* result) {
    for (int i = 0; i < 3; ++i) {
        result[i] = weights[3] * in[i] + (weights[2] * out[i] + (weights[0] * a[i] + weights[1] * b[i]));
    }
}

void HermiteWeights(f32* weights, f32 t) {
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 p = 2.0f * t3 - 3.0f * t2;
    weights[0] = 1.0f + p;
    weights[1] = -p;
    weights[2] = t3 + (t - 2.0f * t2);
    weights[3] = -t2 + t3;
}

f32 EaseTime(f32 t, f32 from, f32 to) {
    f32 sum = from + to;
    if (0.0f == t || 1.0f == t || 0.0f == sum) {
        return t;
    }
    f32 scale;
    if (sum > 1.0f) {
        f32 reciprocal = 1.0f / sum;
        from *= reciprocal;
        to *= reciprocal;
        scale = 0.5f - reciprocal;
    } else {
        scale = 0.5f - 1.0f / sum;
    }
    if (t < from) {
        return t * (t * (scale / from));
    }
    if (t < 1.0f - to) {
        return scale * (2.0f * t - from);
    }
    t = 1.0f - t;
    return 1.0f - t * (t * (scale / to));
}

void MixRotation(const Quaternion* a, const Quaternion* b, Quaternion* result, f32 t) {
    C_QUATSlerp(a, b, result, t);
}

void MixRotationCurve(const Quaternion* a, const Quaternion* out, const Quaternion* in,
                      const Quaternion* b, Quaternion* result, f32 t) {
    C_QUATSquad(a, out, in, b, result, t);
}
