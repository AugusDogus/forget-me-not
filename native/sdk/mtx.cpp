#include "mtx.h"
#include "math_estimates.h"
#include "math_runtime.h"

#include <cmath>
#include <cstring>

// The matched projection code supplies the console's [-1, 0] depth range.
#define tan AwlGameTan
#define tanf MtxTan
extern "C" {
#include "../../libs/bloodyroar/src/dolphin/mtx/mtx44.c"
}
#undef tanf
#undef tan

void PSMTXIdentity(Mtx out) {
    std::memset(out, 0, sizeof(Mtx));
    out[0][0] = out[1][1] = out[2][2] = 1.0f;
}

void PSMTXCopy(const Mtx src, Mtx out) {
    if (src != out) std::memcpy(out, src, sizeof(Mtx));
}

void PSMTXConcat(const Mtx a, const Mtx b, Mtx out) {
    Mtx result;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) {
            const f32 xy = std::fma(a[i][1], b[1][j], a[i][0] * b[0][j]);
            result[i][j] = std::fma(a[i][2], b[2][j], xy);
        }
        result[i][3] += a[i][3];
    }
    PSMTXCopy(result, out);
}

void PSMTXTranspose(const Mtx src, Mtx out) {
    Mtx result{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) result[i][j] = src[j][i];
    }
    PSMTXCopy(result, out);
}

void PSMTXReorder(const Mtx src, ROMtx dest) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) dest[j][i] = src[i][j];
    }
}

u32 PSMTXInverse(const Mtx src, Mtx out) {
    // The game inverts bone matrices in place. Singular bones leave the
    // destination intact, even when the matrix contains a translation.
    Mtx result;
    for (int j = 0; j < 3; ++j) {
        const auto* a = src[(j + 1) % 3];
        const auto* b = src[(j + 2) % 3];
        result[0][j] = std::fma(a[1], b[2], -a[2] * b[1]);
        result[1][j] = std::fma(a[2], b[0], -a[0] * b[2]);
        result[2][j] = std::fma(a[0], b[1], -a[1] * b[0]);
    }
    f32 det = src[0][0] * result[0][0];
    det = std::fma(src[1][0], result[0][1], det);
    det = std::fma(src[2][0], result[0][2], det);
    if (det == 0) return 0;
    const f32 estimate = awl::gekko::reciprocalEstimate(det);
    const f32 inverse = std::fma(-det, estimate * estimate, estimate + estimate);
    for (auto& row : result) {
        for (int i = 0; i < 3; ++i) row[i] *= inverse;
        const f32 xy = std::fma(row[1], src[1][3], row[0] * src[0][3]);
        row[3] = -std::fma(row[2], src[2][3], xy);
    }
    PSMTXCopy(result, out);
    return 1;
}

void PSMTXRotRad(Mtx out, char axis, f32 radians) {
    const int index = (axis | 0x20) - 'x';
    if (index < 0 || index > 2) return;
    const int first = (index + 1) % 3;
    const int second = (index + 2) % 3;
    PSMTXIdentity(out);
    out[first][first] = out[second][second] = static_cast<f32>(AwlGameCos(radians));
    out[second][first] = static_cast<f32>(AwlGameSin(radians));
    out[first][second] = -out[second][first];
}

void PSMTXScale(Mtx out, f32 x, f32 y, f32 z) {
    PSMTXIdentity(out);
    out[0][0] = x;
    out[1][1] = y;
    out[2][2] = z;
}

void PSMTXScaleApply(const Mtx src, Mtx out, f32 x, f32 y, f32 z) {
    const f32 scale[] = {x, y, z};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) out[i][j] = src[i][j] * scale[i];
    }
}

void PSMTXTrans(Mtx out, f32 x, f32 y, f32 z) {
    PSMTXIdentity(out);
    out[0][3] = x;
    out[1][3] = y;
    out[2][3] = z;
}

void PSMTXTransApply(const Mtx src, Mtx out, f32 x, f32 y, f32 z) {
    PSMTXCopy(src, out);
    out[0][3] += x;
    out[1][3] += y;
    out[2][3] += z;
}

// The scalar and array assembly paths in mtxvec.c pair different lanes.
static f32 transform(const f32* row, const Vec& v) {
    return std::fma(row[2], v.z, row[0] * v.x) + (row[1] * v.y + row[3]);
}

void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst) {
    *dst = {transform(m[0], *src), transform(m[1], *src), transform(m[2], *src)};
}

void PSMTXMultVecArray(const Mtx m, const Vec* src, Vec* dst, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        const Vec v = src[i];
        const auto row = [&v](const f32* r) {
            const f32 x = std::fma(r[0], v.x, r[3]);
            return std::fma(r[2], v.z, std::fma(r[1], v.y, x));
        };
        dst[i] = {row(m[0]), row(m[1]), transform(m[2], v)};
    }
}

void PSMTXMultVecSR(const Mtx m, const Vec* src, Vec* dst) {
    const auto row = [src](const f32* r) {
        return std::fma(r[2], src->z, r[0] * src->x + r[1] * src->y);
    };
    *dst = {row(m[0]), row(m[1]), row(m[2])};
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

void C_MTXLightPerspective(Mtx out, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT,
                           f32 transS, f32 transT) {
    const f32 cot = 1.0f / MtxTan(0.5f * fovY * 0.017453293f);
    std::memset(out, 0, sizeof(Mtx));
    out[0][0] = scaleS * (cot / aspect);
    out[1][1] = scaleT * cot;
    out[0][2] = -transS;
    out[1][2] = -transT;
    out[2][2] = -1.0f;
}

void C_MTXLightOrtho(Mtx out, f32 top, f32 bottom, f32 left, f32 right,
                     f32 scaleS, f32 scaleT, f32 transS, f32 transT) {
    const f32 w = 1.0f / (right - left);
    const f32 h = 1.0f / (top - bottom);
    std::memset(out, 0, sizeof(Mtx));
    out[0][0] = 2 * w * scaleS;
    out[0][3] = std::fma(scaleS, w * -(right + left), transS);
    out[1][1] = 2 * h * scaleT;
    out[1][3] = std::fma(scaleT, h * -(top + bottom), transT);
    out[2][3] = 1.0f;
}

f32 PSQUATDotProduct(const Quaternion* p, const Quaternion* q) {
    return std::fma(p->z, q->z, p->x * q->x) + std::fma(p->w, q->w, p->y * q->y);
}

void PSMTXQuat(Mtx out, const Quaternion* q) {
    const auto [x, y, z, w] = *q;
    const f32 square = PSQUATDotProduct(q, q);
    const f32 estimate = awl::gekko::reciprocalEstimate(square);
    const f32 scale = 2.0f * (estimate * std::fma(-square, estimate, 2.0f));
    const f32 xz = std::fma(x, z, y * w);
    const f32 yz = std::fma(y, z, x * w);
    out[0][0] = std::fma(-scale, y * y + z * z, 1.0f);
    out[0][1] = scale * std::fma(x, y, -z * w);
    out[0][2] = scale * xz;
    out[1][0] = scale * std::fma(x, y, z * w);
    out[1][1] = std::fma(-scale, x * x + z * z, 1.0f);
    out[1][2] = scale * (yz - 2 * (x * w));
    out[2][0] = scale * (xz - 2 * (y * w));
    out[2][1] = scale * yz;
    out[2][2] = std::fma(-scale, x * x + y * y, 1.0f);
    out[0][3] = out[1][3] = out[2][3] = 0;
}
