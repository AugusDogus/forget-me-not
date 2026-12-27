#include <cassert>
#include <cmath>
#include <cstring>

#include "game/Camera.h"
#include "game/CameraFrustum.h"
#include "game/DayTimer.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/ShadowCamera.h"

Camera* gCamera;
GameClock* gClock;

namespace ShadowPasses {
ShadowCamera projectionCamera;
ShadowExtents extents;
Mtx lightView, rotation;
} // namespace ShadowPasses

struct OcclusionManager;
extern "C" bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);

static unsigned projections, lightProjections;

void C_MTXOrtho(f32 m[4][4], f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ) {
    assert(m == ShadowPasses::projectionCamera.projection);
    assert(top == 5 && bottom == -4 && left == -3 && right == 2);
    assert(nearZ == 1 && farZ == 1024);
    ++projections;
}

void C_MTXLightOrtho(Mtx m, f32 top, f32 bottom, f32 left, f32 right,
                     f32 scaleS, f32 scaleT, f32 transS, f32 transT) {
    assert(m == ShadowPasses::projectionCamera.texture);
    assert(top == 5 && bottom == -4 && left == -3 && right == 2);
    assert(scaleS == 0.5f && scaleT == -0.5f && transS == 0.5f && transT == 0.5f);
    ++lightProjections;
}

static void shadows() {
    using namespace ShadowPasses;
    SetShadowOrthographicProjection(nullptr, 5, -4, -3, 2, 1, 1024);
    assert(projections == 1 && lightProjections == 1 && projectionCamera.kind == GX_ORTHOGRAPHIC);
    assert(SetShadowExtents(8, 6, 2, 100) == &extents);
    assert(GetShadowExtents() == &extents && extents.nearZ == 2 && extents.farZ == 100);
    assert(extents.halfWidth == 8 && extents.halfHeight == 6);
    assert(GetShadowRotationMatrix() == rotation && GetShadowLightViewMatrix() == lightView);
    PSMTXIdentity(lightView);
    lightView[0][3] = -10;
    // Only XY overlap matters. Touching the edge from outside is insufficient.
    const Vec center = {10, 0, 1000};
    assert(IsSphereInShadowView(nullptr, &center, 0));
    const Vec edges[] = {{1, 0, 0}, {19, 0, 0}, {10, -7, 0}, {10, 7, 0}};
    for (const Vec& point : edges) {
        assert(!IsSphereInShadowView(nullptr, &point, 1));
        assert(IsSphereInShadowView(nullptr, &point, 1.01f));
    }
}

static void sky() {
    GameClock clock;
    DayTimer timer;
    Vec offset;
    clock.Set(0, 0, 0, 0, 6, 0, 0);
    assert(timer.Seconds() == 21600 && timer.SunAngle() == 0);
    CalculateSkyOrbitOffset(&timer, &offset, timer.SunAngle(), 10);
    assert(offset.x == 0 && offset.y == 0 && offset.z == 10);
    const Vec noon = {-5, 5 * std::sqrt(3.0f), 0};
    clock.AddHours(6);
    CalculateSkyOrbitOffset(&timer, &offset, timer.SunAngle(), 10);
    assert(PSVECDistance(&offset, &noon) < 1e-5f);
    clock.AddHours(12);
    assert(timer.Progress(86370, 120) == 0.5f);
    CalculateSkyOrbitOffset(&timer, &offset, timer.SunAngle(), -10);
    assert(PSVECDistance(&offset, &noon) < 1e-5f);
    for (int hour = 0; hour < 24; ++hour) {
        CalculateSkyOrbitOffset(&timer, &offset, timer.SunAngle(), 1);
        assert(std::abs(PSVECMag(&offset) - 1) < 1e-6f);
        clock.AddHours(1);
    }
}

void testCollision();
void testRetailTrees();

static void view() {
    Camera camera;
    assert(gCamera == &camera && !camera.active);
    assert(camera.Direction()->z == 1);
    Mtx m = {{0, 0, 1, -3}, {0, 1, 0, -2}, {-1, 0, 0, 1}};
    camera.SetView(m);
    assert(camera.active && camera.View() == m);
    Vec* pos = camera.Position();
    assert(pos->x == 1 && pos->y == 2 && pos->z == 3);
    assert(camera.Direction()->x == 1 && camera.Depth(pos) == 0);
    Vec front = {6, 5, 7};
    assert(camera.Depth(&front) == 5);
    assert(camera.Depth(&origin) == -1);

    CameraFrustum frustum;
    static_assert(sizeof(CameraFrustum) == 0xD0, "GameCube frustum layout");
    BuildCameraFrustum(&frustum, 90.0f, 2.0f, 1.0f, 5.0f);
    const Vec* corners = GetCameraFrustumCorners(&frustum);
    assert(corners == frustum.corners);
    for (int i = 0; i < 8; ++i) {
        const f32 depth = i < 4 ? 1.0f : 5.0f;
        assert(std::abs(corners[i].x - (i & 1 ? 2 : -2) * depth) < 1e-5f);
        assert(std::abs(corners[i].y - (i & 2 ? -depth : depth)) < 1e-5f);
        assert(corners[i].z == -depth);
    }
    // The game measures the radius to a near corner. The view above maps
    // the midpoint (0, 0, -3) to (4, 2, 3) in world coordinates.
    assert(std::abs(frustum.radius - 3) < 1e-5f);
    Vec low, high;
    GetCameraFrustumWorldBounds(&frustum, &low, &high);
    const Vec expectedLow = {1, -1, 0}, expectedHigh = {7, 5, 6};
    assert(PSVECDistance(&low, &expectedLow) < 1e-5f);
    assert(PSVECDistance(&high, &expectedHigh) < 1e-5f);
    camera.Reset();
    assert(!camera.active);
}

static void bounds() {
    Bounds box(6, 24, 8, 0, 0, 0);
    assert(box.center.x == 3 && box.center.y == 12 && box.center.z == 4);
    assert(box.radius == 13 && box.radiusXZ == 5 && box.height == 24);
    Mtx m = {{2, 0, 0, 1}, {0, 2, 0, 2}, {0, 0, 2, 3}};
    box.Transform(m);
    assert(box.center.x == 7 && box.center.y == 26 && box.center.z == 11);
    assert(box.radius == 26 && box.radiusXZ == 5 && box.height == 24);
}

static void lines() {
    Vec a = {0, 3, 0}, b = {4, 1, 0};
    Vec c = {1, 2, -1}, d = {1, 2, 1};
    Vec result = {0, 88, 0};
    assert(IntersectXZ(&result, &a, &b, &c, &d));
    assert(result.x == 1 && result.y == 88 && result.z == 0);
    assert(CrossesAbove(&a, &b, &c, &d));
    assert(!CrossesAbove(&c, &d, &a, &b));
    assert(IntersectXZ(NULL, &a, &b, &a, &d));
    assert(!IntersectXZ(NULL, &a, &b, &d, &a));
    assert(!IntersectXZ(NULL, &a, &b, &b, &d));
    assert(!IntersectXZ(NULL, &a, &b, &a, &b));
    Vec outside = {7, 0, -1};
    ClosestPointXZ(&result, &a, &b, &outside);
    assert(result.x == 4 && result.y == 88 && result.z == 0);
    ProjectPointXZ(&result, &a, &b, &outside);
    assert(result.x == 7 && result.y == 88 && result.z == 0);
    ProjectPointXZ(&result, &b, &b, &outside);
    assert(result.x == b.x && result.y == b.y && result.z == b.z);
}

static void triangles() {
    Vec floor[] = {{0, 0, 0}, {10, 20, 0}, {0, 30, 10}};
    Vec reversed[] = {floor[2], floor[1], floor[0]};
    for (int x = -1; x <= 11; ++x) {
        for (int z = -1; z <= 11; ++z) {
            Vec p = {f32(x), 99, f32(z)};
            bool inside = x >= 0 && z >= 0 && x + z <= 10;
            assert(InsideTriangleXZ(floor, &p) == inside);
            assert(InsideTriangleXZ(reversed, &p) == inside);
            assert(TriangleHeight(floor, &p) == 2 * x + 3 * z);
        }
    }
}

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--disc") == 0) {
        testRetailTrees();
        return 0;
    }
    extern Vec directions[4];
    assert(directions[0].z == -1 && directions[1].z == 1);
    assert(directions[2].x == -1 && directions[3].x == 1);
    assert(std::abs(PSVECMag(&axisNorthEast) - 1.0f) < 1e-6f);
    sky();
    shadows();
    view();
    assert(gCamera == NULL);
    bounds();
    lines();
    triangles();
    testCollision();
}
