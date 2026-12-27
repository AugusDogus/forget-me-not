#include "sysdolphin/baselib/mtx.h"

extern double __frsqrte(double value);
extern double cos(double angle);
extern double sin(double angle);
extern double asin(double value);
extern double atan2(double y, double x);

static inline f32 mtxSqrt(f32 d) {
    volatile f32 y;
    if (d > 0.0f) {
        f64 r = __frsqrte(d);
        r = 0.5 * r * (3.0 - ((f64) d * (r * r)));
        r = 0.5 * r * (3.0 - ((f64) d * (r * r)));
        r = 0.5 * r * (3.0 - ((f64) d * (r * r)));
        y = (f32) ((f64) d * r);
        return y;
    }
    return d;
}

static inline f32 safeAtan2(f32 y, f32 x) {
    if (0.0f == x) {
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    return atan2(y, x);
}

static inline f32 safeAsin(f32 x) {
    if (x >= 1.0f) {
        return 1.5707964f;
    }
    if (x <= -1.0f) {
        return -1.5707964f;
    }
    return asin(x);
}

void HSD_MtxGetRotation(Mtx m, Vec *out) {
    f32 lx, ly, lz;
    lx = mtxSqrt(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
    if (!(lx < 1.17549435e-38f)) {
        ly = mtxSqrt(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
        if (!(ly < 1.17549435e-38f)) {
            lz = mtxSqrt(m[0][2] * m[0][2] + m[1][2] * m[1][2] + m[2][2] * m[2][2]);
            if (!(lz < 1.17549435e-38f)) {
                out->y = safeAsin(-m[2][0] / lx);
                if ((f32) cos(out->y) >= 1.17549435e-38f) {
                    out->x = safeAtan2(m[2][1] / ly, m[2][2] / lz);
                    out->z = safeAtan2(m[1][0], m[0][0]);
                } else {
                    out->x = safeAtan2(m[0][1], m[1][1]);
                    out->z = 0.0f;
                }
                return;
            }
        }
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
}

void HSD_MtxSRT(Mtx m, Vec *scale, Vec *rotation, Vec *translation, Vec *parentScale) {
    f32 sinX, cosX, sinY, cosY, sinZ, cosZ;
    f32 xx, xy, xz, yx, yy, yz, zx, zy, zz;

    sinX = sin(rotation->x);
    cosX = cos(rotation->x);
    sinY = sin(rotation->y);
    cosY = cos(rotation->y);
    sinZ = sin(rotation->z);
    cosZ = cos(rotation->z);
    xx = yx = zx = scale->x;
    xy = yy = zy = scale->y;
    xz = yz = zz = scale->z;
    if (parentScale != NULL) {
        f32 ix = 1.0 / parentScale->x;
        f32 iy = 1.0 / parentScale->y;
        f32 iz = 1.0 / parentScale->z;
        xy *= parentScale->y * ix;
        xz *= parentScale->z * ix;
        yx *= parentScale->x * iy;
        yz *= parentScale->z * iy;
        zx *= parentScale->x * iz;
        zy *= parentScale->y * iz;
    }
    m[0][0] = cosZ * (xx * cosY);
    m[1][0] = sinZ * (yx * cosY);
    m[2][0] = -zx * sinY;
    m[0][1] = xy * ((cosZ * (sinX * sinY)) - (cosX * sinZ));
    m[1][1] = yy * ((sinZ * (sinX * sinY)) + (cosX * cosZ));
    m[2][1] = cosY * (zy * sinX);
    m[0][2] = xz * ((cosZ * (cosX * sinY)) + (sinX * sinZ));
    m[1][2] = yz * ((sinZ * (cosX * sinY)) - (sinX * cosZ));
    m[2][2] = cosY * (zz * cosX);
    m[0][3] = translation->x;
    m[1][3] = translation->y;
    m[2][3] = translation->z;
}

