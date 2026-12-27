#include "game/CameraPreset.h"
#include "game/VectorMath.h"

extern "C" {
double atan2(double, double);
void ApplyOrbitCameraSettings(void*, const CameraPreset*);

struct MiniCamera {
    u8 data[0x1BC];
    CameraPreset camera;
};

void SetMinigameCameraLookAt(MiniCamera* self, Vec eye, Vec target, Vec up) {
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
}
