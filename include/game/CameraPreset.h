#ifndef GAME_CAMERA_PRESET_H
#define GAME_CAMERA_PRESET_H

#include "dolphin/mtx.h"

struct CameraPreset {
    Vec position;
    Vec target;
    Vec rotation;
    Vec up;
    f32 distance;
    f32 aspect;
    f32 fieldOfView;
    f32 nearPlane;
    f32 farPlane;
};

#endif
