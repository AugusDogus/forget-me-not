#include "game/CameraPreset.h"
#include "game/VectorMath.h"

struct OrbitView {
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled;
    bool limited;
    Vec minimum;
    Vec maximum;
};

extern "C" {
Vec* ComputeOrbitCameraUp(const OrbitView*, Vec*);
void BuildLookAtMatrix(Mtx, const Vec*, const Vec*, const Vec*);

void SetOrbitCameraEye(OrbitView* self, const Vec* eye) {
    Vec target;
    Vec up;
    CopyVector(&self->position, eye);
    PSVECAdd(&self->settings.position, &self->settings.target, &target);
    ComputeOrbitCameraUp(self, &up);
    BuildLookAtMatrix(self->view, &self->position, &up, &target);
}
}
