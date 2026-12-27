#include "game/CameraFrustum.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif
#include "game/Directions.h"
#include "game/ShadowManager.h"
#include "game/TaskCallbacks.inl"

ShadowManager::~ShadowManager() {
    ReleaseShadowResources(this);
}

namespace ShadowPasses {
// Data pool starts with the default target and the source name used by shadow setup.
Vec defaultTarget = {0.0f, 0.0f, 0.0f};
char source[] = "Shadow.cpp";

ShadowCamera projectionCamera;
CameraFrustum bounds;
f32 savedProjection[7];
ShadowExtents extents;
Mtx lightView, rotation, transform;

struct BlendPass : DrawTask {
    virtual ~BlendPass();
    s32 Draw(u32);
};

struct CapturePass : DrawTask {
    virtual ~CapturePass();
    s32 Draw(u32);
};

Pass40::~Pass40() {}

Pass50::~Pass50() {}

Pass20::~Pass20() {}

BlendPass::~BlendPass() {}

CapturePass::~CapturePass() {}

static Pass40 pass40;
static Pass50 pass50;
static Pass20 pass20;
static BlendPass blendPass;
static CapturePass capturePass;

static Vec transformed[8];
static Mtx camera;
static Vec light;
static Vec up;
#ifdef AWL_HOST
Vec ground __asm__("shadowGroundPoint");
#else
static Vec ground;
#endif

extern "C" {
extern bool shadowManagerInitialized;
extern bool shadowFogEnabled;
extern f32 shadowPassStrength;
extern const Vec* shadowBoundsPoints;
extern u32 shadowBoundsPointCount;
extern s32 shadowBoundsInWorldSpace;

void PSMTXMultVecArray(const Mtx m, const Vec* src, Vec* dst, u32 count);
f64 atan2(f64 y, f64 x);
void BuildPlanarShadowMatrix(Mtx, const Vec&, const Vec&, const Vec&);

void PrepareShadowPasses(ShadowManager* self, const Mtx view, const Vec& direction, const Vec& vertical,
                 f32 strength) {
    if (!shadowManagerInitialized) {
        return;
    }

    PSMTXCopy(view, camera);
    light.x = direction.x;
    light.y = direction.y;
    light.z = direction.z;
    up.x = vertical.x;
    up.y = vertical.y;
    up.z = vertical.z;
    shadowPassStrength = strength;
    f32 length = PSVECMag(&light);
    if (length != 0.0f) {
        PSVECScale(&light, &light, 1.0f / length);
    } else {
        light.x = unitZ.x;
        light.y = unitZ.y;
        light.z = unitZ.z;
    }

    Mtx look;
    Vec eye = {0.0f, 0.0f, 0.0f};
    C_MTXLookAt(look, &eye, &up, &light);
    if (light.x != 0.0f || light.z != 0.0f) {
        PSMTXRotRad(rotation, 'y', atan2(-light.x, -light.z));
    } else {
        PSMTXIdentity(rotation);
    }
    if (shadowBoundsInWorldSpace == 0) {
        Mtx model, inverse;
        PSMTXInverse(camera, inverse);
        PSMTXConcat(look, inverse, model);
#ifdef AWL_HOST
        // Only camera-space bounds follow the view. Keep the map texture and
        // any explicit world-space bounds at their original size.
        for (int row = 0; row < 3; ++row)
            model[row][0] *= awl::gx::display().scale();
#endif
        PSMTXMultVecArray(model, shadowBoundsPoints, transformed, shadowBoundsPointCount);
    } else {
        PSMTXMultVecArray(look, shadowBoundsPoints, transformed, shadowBoundsPointCount);
    }

    Vec min;
    Vec max;
    min.x = max.x = transformed[0].x;
    min.y = max.y = transformed[0].y;
    min.z = max.z = transformed[0].z;
    for (u32 i = 1; i < shadowBoundsPointCount; ++i) {
        const Vec& p = transformed[i];
        if (p.x < min.x)
            min.x = p.x;
        if (p.y < min.y)
            min.y = p.y;
        if (p.z < min.z)
            min.z = p.z;
        if (p.x > max.x)
            max.x = p.x;
        if (p.y > max.y)
            max.y = p.y;
        if (p.z > max.z)
            max.z = p.z;
    }

    max.z += 100.0f;
    f32 centerX = (min.x + max.x) / 2.0f;
    f32 centerY = (min.y + max.y) / 2.0f;
    f32 width = max.x - centerX;
    f32 height = max.y - centerY;
    f32 depth = max.z - min.z;
    if (width <= 0.0f)
        width = 1.0f;
    if (height <= 0.0f)
        height = 1.0f;
    if (depth <= 0.0f)
        depth = 1.0f;
    PSMTXTransApply(look, look, -centerX, -centerY, -max.z);
    if (shadowFogEnabled) {
        SetShadowOrthographicProjection(self, height, -height, -width, width, 1.0f, 1024.0f);
    } else {
        SetShadowOrthographicProjection(self, height, -height, -width, width, 0.0f, depth);
    }
    SetShadowExtents(width, height, 0.0f, depth);
    PSMTXCopy(look, lightView);
    PSMTXConcat(projectionCamera.texture, look, transform);

    if (shadowFogEnabled) {
        Mtx projected;
        Vec normal = {0.0f, 1.0f, 0.0f};
        BuildPlanarShadowMatrix(projected, ground, normal, light);
        PSMTXConcat(camera, projected, projected);
        lightView[2][0] = projected[2][0];
        lightView[2][1] = projected[2][1];
        lightView[2][2] = projected[2][2];
        lightView[2][3] = projected[2][3];
    }

    TaskManager* tasks = gTasks;
    tasks->DrawQueue::Register(self, 0x10);
    tasks->DrawQueue::Register(&pass40, 0x40);
    tasks->DrawQueue::Register(&pass50, 0x50);
    tasks->DrawQueue::Register(&pass20, 0x20);
    tasks->DrawQueue::Register(&blendPass, 0x60);
    tasks->DrawQueue::Register(&capturePass, 0x100);
}
}
} // namespace ShadowPasses
