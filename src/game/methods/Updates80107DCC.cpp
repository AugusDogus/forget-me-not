#include "game/OrbitCamera.h"

extern "C" {
void BuildAxisRotationMatrix(Mtx, char, f32);
extern const Vec unitZVector;
}

extern "C" void GetOrbitCameraDirection(const OrbitCamera* camera, Vec* direction) {
    Mtx rotation, yaw, pitch;
    BuildAxisRotationMatrix(pitch, 'x', camera->rotation.x);
    BuildAxisRotationMatrix(yaw, 'y', camera->rotation.y);
    PSMTXConcat(yaw, pitch, rotation);
    PSMTXMultVec(rotation, &unitZVector, direction);
}
