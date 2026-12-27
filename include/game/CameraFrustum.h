#ifndef GAME_CAMERA_FRUSTUM_H
#define GAME_CAMERA_FRUSTUM_H

#include "dolphin/mtx.h"

struct CameraFrustum {
    Vec corners[8];
    Vec transformed[8];
    Vec center;
    f32 radius;
};

extern "C" {
void BuildCameraFrustum(CameraFrustum* frustum, f32 fov, f32 aspect, f32 nearZ, f32 farZ);
const Vec* GetCameraFrustumCorners(const CameraFrustum* frustum);
void GetCameraFrustumWorldBounds(const CameraFrustum* frustum, Vec* minimum, Vec* maximum);
}

#endif
