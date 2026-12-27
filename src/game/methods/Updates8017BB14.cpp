#include "game/OrbitCamera.h"

extern "C" {
void BuildAxisRotationMatrix(Mtx, char, f32);

Vec* ComputeOrbitCameraUp(const OrbitView* self, Vec* up) {
    Mtx yaw, pitch;
    BuildAxisRotationMatrix(pitch, 'x', self->settings.rotation.x + self->orbitRotation.x);
    BuildAxisRotationMatrix(yaw, 'y', self->settings.rotation.y + self->orbitRotation.y);
    PSMTXConcat(yaw, pitch, yaw);
    PSMTXMultVec(yaw, &self->settings.up, up);
    return up;
}
}
