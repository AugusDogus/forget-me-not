#ifndef GAME_ORBIT_CAMERA_H
#define GAME_ORBIT_CAMERA_H

#include "game/CameraPreset.h"

// Event cameras and actor turns share this eye and target controller.
struct OrbitCamera {
    Vec eye;
    const Vec* target;
    Vec center;
    Vec offset;
    f32 distance;
    Vec rotation;
    u32 flags;
    bool changed;

    OrbitCamera();
    virtual ~OrbitCamera();

    void Detach();
    void SetDistance(f32 value);
    void SetEye(const Vec& point);
    void SetCenter(const Vec& point);
    void SetAngles(f32 pitch, f32 yaw);
};

namespace Cast {
// Cast imports the shared controller's constructor and destructor under its own namespace.
struct OrbitCamera : ::OrbitCamera {
    OrbitCamera();
    virtual ~OrbitCamera();
};

struct Turn : OrbitCamera {
    Turn();

    bool Advance(f32 yaw, f32 step);
    void Direction(Vec* direction);
    f32 angle, speed;
};
} // namespace Cast

// Field views store the projection preset and the resulting camera pose.
struct OrbitView {
#ifdef AWL_HOST
    OrbitView();
    void SetYaw(f32 yaw) {
        if (enabled) {
            settings.rotation.y = yaw;
        }
    }
#endif
    struct Position {
        Vec value;
    };

    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Position position;
    Vec orbitRotation;
    bool enabled;
    bool limited;
    Vec minimum;
    Vec maximum;
};

extern "C" {
void RecomputeOrbitCameraEye(OrbitCamera* camera);
void RecomputeOrbitCameraCenter(OrbitCamera* camera);
void RecomputeCameraOrbit(OrbitCamera& camera);
void SetOrbitCameraDistance(OrbitCamera* camera, f32 distance);
void UpdateOrbitCamera(OrbitCamera& camera);
void BuildOrbitCameraRotation(OrbitCamera& camera, Mtx rotation);
void GetOrbitCameraDirection(const OrbitCamera* camera, Vec* direction);

void ApplyOrbitCameraSettings(OrbitView* view, const CameraPreset* settings);
void UpdateOrbitCameraView(OrbitView* view);
Vec* ComputeOrbitCameraPosition(const OrbitView* view, Vec* position);
Vec* ComputeOrbitCameraTarget(const OrbitView* view, Vec* target);
Vec* ComputeOrbitCameraUp(const OrbitView* view, Vec* up);
Vec* ClampOrbitCameraPosition(OrbitView* view, Vec* position);
}

#endif
