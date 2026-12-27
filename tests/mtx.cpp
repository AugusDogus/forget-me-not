#include <cassert>
#include <cmath>
#include <cstring>

#include "dolphin/mtx.h"

// Host equivalents of the paired-single SDK operations used by these tests.
void PSVECAdd(const Vec* a, const Vec* b, Vec* result) {
    *result = {a->x + b->x, a->y + b->y, a->z + b->z};
}

void PSVECSubtract(const Vec* a, const Vec* b, Vec* result) {
    *result = {a->x - b->x, a->y - b->y, a->z - b->z};
}

void PSVECScale(const Vec* v, Vec* result, f32 scale) {
    *result = {v->x * scale, v->y * scale, v->z * scale};
}

void PSVECCrossProduct(const Vec* a, const Vec* b, Vec* result) {
    *result = {a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z,
               a->x * b->y - a->y * b->x};
}

f32 PSVECDotProduct(const Vec* a, const Vec* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

f32 PSVECSquareMag(const Vec* v) {
    return PSVECDotProduct(v, v);
}

f32 PSVECMag(const Vec* v) {
    return std::sqrt(PSVECSquareMag(v));
}

void PSVECNormalize(const Vec* v, Vec* result) {
    PSVECScale(v, result, 1.0f / PSVECMag(v));
}

f32 PSVECDistance(const Vec* a, const Vec* b) {
    Vec diff;
    PSVECSubtract(a, b, &diff);
    return PSVECMag(&diff);
}

void PSMTXMultVec(const Mtx m, const Vec* v, Vec* result) {
    auto row = [v, m](int i) {
        return m[i][0] * v->x + m[i][1] * v->y + m[i][2] * v->z + m[i][3];
    };
    *result = {row(0), row(1), row(2)};
}

void PSMTXMultVecSR(const Mtx m, const Vec* v, Vec* result) {
    auto row = [v, m](int i) {
        return m[i][0] * v->x + m[i][1] * v->y + m[i][2] * v->z;
    };
    *result = {row(0), row(1), row(2)};
}

void C_MTXLookAt(Mtx out, const Vec* eye, const Vec* up, const Vec* target) {
    Vec axes[3];
    PSVECSubtract(eye, target, &axes[2]);
    PSVECNormalize(&axes[2], &axes[2]);
    PSVECCrossProduct(up, &axes[2], &axes[0]);
    PSVECNormalize(&axes[0], &axes[0]);
    PSVECCrossProduct(&axes[2], &axes[0], &axes[1]);
    for (int i = 0; i < 3; ++i) {
        out[i][0] = axes[i].x;
        out[i][1] = axes[i].y;
        out[i][2] = axes[i].z;
        out[i][3] = -PSVECDotProduct(&axes[i], eye);
    }
}

f32 PSQUATDotProduct(const Quaternion* p, const Quaternion* q) {
    return p->x*q->x + p->y*q->y + p->z*q->z + p->w*q->w;
}

u32 PSMTXInverse(const Mtx src, Mtx inv) {
    // Bones can have nonuniform scale and the game inverts them in place.
    Vec rows[3], columns[3];
    for (int i = 0; i < 3; ++i) rows[i] = {src[i][0], src[i][1], src[i][2]};
    for (int i = 0; i < 3; ++i) {
        PSVECCrossProduct(&rows[(i + 1) % 3], &rows[(i + 2) % 3], &columns[i]);
    }
    f32 determinant = PSVECDotProduct(&rows[0], &columns[0]);
    if (determinant == 0) return 0;
    Mtx result;
    for (int j = 0; j < 3; ++j) {
        result[0][j] = columns[j].x / determinant;
        result[1][j] = columns[j].y / determinant;
        result[2][j] = columns[j].z / determinant;
    }
    for (int i = 0; i < 3; ++i) {
        result[i][3] = 0;
        for (int j = 0; j < 3; ++j) result[i][3] -= result[i][j] * src[j][3];
    }
    PSMTXCopy(result, inv);
    return 1;
}

void PSMTXIdentity(Mtx out) {
    std::memset(out, 0, sizeof(Mtx));
    out[0][0] = out[1][1] = out[2][2] = 1.0f;
}

void PSMTXCopy(const Mtx src, Mtx out) {
    std::memcpy(out, src, sizeof(Mtx));
}

void PSMTXRotRad(Mtx out, char axis, f32 angle) {
    PSMTXIdentity(out);
    if (axis == 'z') {
        out[0][0] = out[1][1] = std::cos(angle);
        out[1][0] = std::sin(angle);
        out[0][1] = -out[1][0];
    } else {
        assert(axis == 'y');
        out[0][0] = out[2][2] = std::cos(angle);
        out[0][2] = std::sin(angle);
        out[2][0] = -out[0][2];
    }
}

void PSMTXScale(Mtx out, f32 x, f32 y, f32 z) {
    PSMTXIdentity(out);
    out[0][0] = x;
    out[1][1] = y;
    out[2][2] = z;
}

void PSMTXTransApply(const Mtx src, Mtx out, f32 x, f32 y, f32 z) {
    if (src != out) {
        PSMTXCopy(src, out);
    }
    out[0][3] += x;
    out[1][3] += y;
    out[2][3] += z;
}

f32 PSVECSquareDistance(const Vec* a, const Vec* b) {
    Vec delta;
    PSVECSubtract(a, b, &delta);
    return PSVECSquareMag(&delta);
}

void PSMTXConcat(const Mtx a, const Mtx b, Mtx out) {
    Mtx result;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) {
            result[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
        }
        result[i][3] += a[i][3];
    }
    PSMTXCopy(result, out);
}

void PSMTXQuat(Mtx out, const Quaternion* q) {
    const f32 x = q->x, y = q->y, z = q->z, w = q->w;
    const f32 scale = 2.0f / (x*x + y*y + z*z + w*w);
    out[0][0] = 1 - scale * (y*y + z*z);
    out[0][1] = scale * (x*y - z*w);
    out[0][2] = scale * (x*z + y*w);
    out[1][0] = scale * (x*y + z*w);
    out[1][1] = 1 - scale * (x*x + z*z);
    out[1][2] = scale * (y*z - x*w);
    out[2][0] = scale * (x*z - y*w);
    out[2][1] = scale * (y*z + x*w);
    out[2][2] = 1 - scale * (x*x + y*y);
    out[0][3] = out[1][3] = out[2][3] = 0;
}
