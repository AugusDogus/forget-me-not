#include "dolphin/mtx.h"

extern "C" void BuildPlanarShadowMatrix(Mtx out, const Vec& point, const Vec& normal, const Vec& light) {
    f32 dot;
    const f32 a = normal.x, b = normal.y, c = normal.z;
    const f32 x = light.x, y = light.y, z = light.z;
    f32 w = 0.0f; // Directional light in homogeneous coordinates.
    const f32 d = -(a * point.x + b * point.y + c * point.z);
    dot = a * x + b * y + c * z + d * w;
    const f32 nx = -x, ny = -y, nz = -z;
    out[0][0] = dot - a * x;
    out[0][1] = nx * b;
    out[0][2] = nx * c;
    out[0][3] = nx * d;
    out[1][0] = ny * a;
    out[1][1] = dot - b * y;
    out[1][2] = ny * c;
    out[1][3] = ny * d;
    out[2][0] = nz * a;
    out[2][1] = nz * b;
    out[2][2] = dot - c * z;
    out[2][3] = nz * d;

    const f32 scale = dot != 0.0f ? 1.0f / dot : 0.0f;
    PSMTXScaleApply(out, out, scale, scale, scale);
}
