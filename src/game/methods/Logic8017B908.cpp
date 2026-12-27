#include "game/OrbitCamera.h"

extern "C" {
Vec* ComputeOrbitCameraPosition(const OrbitView* self, Vec* position) {
    Mtx yaw, pitch;
    Vec target;
    Vec axis;
    Vec offset;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = self->settings.distance;

    PSMTXRotRad(pitch, 'x', self->settings.rotation.x + self->orbitRotation.x);
    PSMTXRotRad(yaw, 'y', self->settings.rotation.y + self->orbitRotation.y);
    PSMTXConcat(yaw, pitch, yaw);
    PSMTXMultVec(yaw, &axis, &offset);

    PSVECAdd(&self->settings.position, &self->settings.target, &target);
    PSVECAdd(&target, &offset, position);
    return position;
}

Vec* ComputeOrbitCameraTarget(const OrbitView* self, Vec* target) {
    Mtx yaw, pitch;
    Vec axis;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = -2.0f * self->settings.distance;

    PSMTXRotRad(pitch, 'x',
                self->lookRotation.x + (self->settings.rotation.x + self->orbitRotation.x));
    PSMTXRotRad(yaw, 'y',
                self->lookRotation.y + (self->settings.rotation.y + self->orbitRotation.y));
    PSMTXConcat(yaw, pitch, yaw);
    PSMTXMultVec(yaw, &axis, &axis);

    PSVECAdd(&axis, &self->position.value, target);
    return target;
}
}
