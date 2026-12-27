#include "sdk/mtx.h"

#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

bool near(float a, float b) { return std::fabs(a - b) < 0.00001f; }

void transforms() {
    Mtx a, b, inverse;
    PSMTXTrans(a, 3, -4, 1);
    PSMTXScaleApply(a, a, 2, 3, -4);
    PSMTXTransApply(a, a, -1, 2, 3);
    check(a[0][3] == 5 && a[1][3] == -10 && a[2][3] == -1, "Wrong translation/scale order");
    PSMTXRotRad(b, 'X', 1.57079633f);
    PSMTXConcat(a, b, b);
    Vec v[] = {{1, 2, 3}, {-1, 4, 0}};
    PSMTXMultVecArray(b, v, v, 2);
    check(near(v[0].x, 7) && near(v[0].y, -19) && near(v[0].z, -9) &&
              near(v[1].x, 3) && near(v[1].y, -10) && near(v[1].z, -17),
          "Array multiplication failed in place");
    PSMTXCopy(b, inverse);
    check(PSMTXInverse(inverse, inverse), "Nonsingular matrix was rejected");
    PSMTXMultVec(inverse, v, v);
    check(near(v->x, 1) && near(v->y, 2) && near(v->z, 3), "Affine inverse changed the point");
    PSMTXTranspose(b, b);
    check(near(b[1][2], -4) && b[0][3] == 0 && b[1][3] == 0 && b[2][3] == 0,
          "Transpose lost a basis vector or retained translation");
    PSMTXScale(a, 1, 0, 1);
    PSMTXCopy(b, inverse);
    check(!PSMTXInverse(a, inverse) && !std::memcmp(b, inverse, sizeof(Mtx)),
          "A singular inverse must preserve its destination");
}

void rotation() {
    const Quaternion start{0, 0, 0, 1}, end{0, 1, 0, 0};
    Quaternion q;
    C_QUATSquad(&start, &start, &end, &end, &q, 0.5f);
    Mtx m;
    PSMTXQuat(m, &q);
    C_QUATMtx(&q, m);
    check(near(PSQUATDotProduct(&q, &q), 1) && near(q.y, q.w), "Quaternion round trip failed");
    Vec x{1, 0, 0};
    PSMTXTransApply(m, m, 1, 2, 3);
    PSMTXMultVecSR(m, &x, &x);
    check(near(x.x, 0) && near(x.y, 0) && near(x.z, -1), "Rotation translated a direction");
    const Vec zero{}, y{0, 1, 0};
    PSVECCrossProduct(&x, &y, &x);
    check(near(x.x, 1) && near(PSVECDistance(&x, &zero), 1) && PSVECMag(&zero) == 0,
          "Vector basis, distance or zero length changed");
}

void projection() {
    Mtx44 m;
    C_MTXPerspective(m, 90, 2, 1, 101);
    check(near(m[0][0], 0.5f) && near(m[1][1], 1) && m[3][2] == -1 &&
              near(-m[2][2] + m[2][3], -1) && near(-101 * m[2][2] + m[2][3], 0),
          "Wrong perspective depth range");
    C_MTXFrustum(m, 3, -1, -3, 1, 2, 12);
    check(m[0][2] == -0.5f && m[1][2] == 0.5f, "Frustum center changed");
    C_MTXOrtho(m, 0, 480, 0, 640, 1, 11);
    check(m[0][3] == -1 && m[1][3] == 1 && near(m[2][2], -0.1f), "Wrong orthographic origin");
    Mtx light;
    C_MTXLightOrtho(light, 3, -1, -3, 1, 2, -2, 0.5f, 0.25f);
    check(light[0][3] == 1.5f && light[1][3] == 1.25f && light[2][3] == 1,
          "Orthographic light coordinates changed");
    C_MTXLightPerspective(light, 90, 2, 2, -2, 0.5f, 0.25f);
    check(near(light[0][0], 1) && near(light[1][1], -2) && light[1][2] == -0.25f,
          "Perspective light coordinates changed");
    Vec eye{1, 2, 3}, up{0, 1, 0}, target{1, 2, 0};
    C_MTXLookAt(light, &eye, &up, &target);
    PSMTXMultVec(light, &eye, &eye);
    check(near(PSVECMag(&eye), 0), "Look-at did not map the camera to the origin");
}
} // namespace

int main() try {
    transforms();
    rotation();
    projection();
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
