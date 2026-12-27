#include "game/CameraPreset.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"
#include "game/Camera.h"
extern "C" {
void RefreshFieldCameraPlane(FieldView*);
void ApplyOrbitCameraProjection(OrbitView*);
double atan2(double, double);
}

MinigameView::MinigameView(const CameraPreset& settings) : camera(settings) {
    ApplyOrbitCameraSettings(this, &camera);
}

s32 MinigameView::BeginUpdate(u32) {
    ApplyOrbitCameraSettings(this, &camera);
    RefreshFieldCameraPlane(this);
    gTasks->UpdateQueue::Register(this, 1);
    gTasks->DrawQueue::Register(this, 1);
    return 0;
}

s32 MinigameView::LateUpdate(u32) {
    gCamera->SetView(view);
    ApplyOrbitCameraProjection(this);
    return 0;
}

s32 MinigameView::Draw(u32 events) { return LateUpdate(events); }

MinigameView::MinigameView(Vec eye, Vec target, Vec up) {
    MinigameView* self = this;
#else
extern "C" {
double atan2(double, double);
void ApplyOrbitCameraSettings(void*, const CameraPreset*);

struct MiniCamera {
    u8 data[0x1BC];
    CameraPreset camera;
};

void SetMinigameCameraLookAt(MiniCamera* self, Vec eye, Vec target, Vec up) {
#endif
    self->camera.position = target;
    Vec zero = {0.0f, 0.0f, 0.0f};
    self->camera.target = zero;
    f32 x = eye.x - target.x;
    f32 y = eye.y - target.y;
    f32 z = eye.z - target.z;
    f32 horizontal = SquareRoot(x * x + z * z);
    f32 yaw = atan2(x, z);
    self->camera.rotation.x = -static_cast<f32>(atan2(y, horizontal));
    self->camera.rotation.y = yaw;
    self->camera.rotation.z = 0.0f;
    self->camera.up = up;
    self->camera.distance = SquareRoot(x * x + y * y + z * z);
    self->camera.aspect = 4.0f / 3.0f;
    self->camera.fieldOfView = 20.0f;
    self->camera.nearPlane = 1.0f;
    self->camera.farPlane = 1024.0f;
    ApplyOrbitCameraSettings(self, &self->camera);
}
#ifndef AWL_HOST
}
#endif
