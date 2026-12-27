#include "game/VectorMath.h"
#include "game/Directions.h"
#include "game/OrbitCamera.h"
#include "dolphin/gx/GXTransform.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

extern "C" {
static CameraPreset defaultCamera = {
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    3.0f, 4.0f / 3.0f, 20.0f, 0.3f, 1024.0f,
};

void C_MTXPerspective(f32 projection[4][4], f32 fov, f32 aspect, f32 nearZ, f32 farZ);

OrbitView* ConstructOrbitCamera(OrbitView* self) {
    OrbitView::Position initial = {origin};
    self->position = initial;
    self->limited = false;
    PSMTXIdentity(self->view);
    CopyVector(&self->lookRotation, &origin);
    CopyVector(&self->orbitRotation, &origin);
    self->enabled = true;
    ApplyOrbitCameraSettings(self, &defaultCamera);
    return self;
}

void ApplyOrbitCameraSettings(OrbitView* self, const CameraPreset* settings) {
    self->settings = *settings;
    f32 projection[4][4];
    C_MTXPerspective(projection, self->settings.fieldOfView, self->settings.aspect,
                     self->settings.nearPlane, self->settings.farPlane);
#ifdef AWL_HOST
    projection[0][0] /= awl::gx::display().scale();
#endif
    GXSetProjection(projection, GX_PERSPECTIVE);
    UpdateOrbitCameraView(self);
}

Vec* ClampOrbitCameraPosition(OrbitView* self, Vec* position) {
    if (self->limited) {
        if (position->x < self->minimum.x) {
            position->x = self->minimum.x;
        }
        if (position->x > self->maximum.x) {
            position->x = self->maximum.x;
        }
        if (position->y < self->minimum.y) {
            position->y = self->minimum.y;
        }
        if (position->y > self->maximum.y) {
            position->y = self->maximum.y;
        }
        if (position->z < self->minimum.z) {
            position->z = self->minimum.z;
        }
        if (position->z > self->maximum.z) {
            position->z = self->maximum.z;
        }
    }
    return position;
}
}
