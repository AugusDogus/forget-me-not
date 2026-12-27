#ifndef GAME_SHADOW_CAMERA_H
#define GAME_SHADOW_CAMERA_H

#include "dolphin/gx/GXEnum.h"
#include "dolphin/mtx.h"

struct ShadowManager;

struct ShadowExtents {
    f32 halfWidth, halfHeight;
    f32 nearZ, farZ;
};

namespace ShadowPasses {
struct ShadowCamera {
    Mtx view;
    f32 projection[4][4];
    Mtx texture;
    GXProjectionType kind;
};

extern ShadowCamera projectionCamera;
extern f32 savedProjection[7];
extern ShadowExtents extents;
extern Mtx lightView, rotation, transform;
} // namespace ShadowPasses

extern "C" {
void SetShadowOrthographicProjection(ShadowManager*, f32 top, f32 bottom, f32 left, f32 right,
                                     f32 nearZ, f32 farZ);
ShadowExtents* SetShadowExtents(f32 halfWidth, f32 halfHeight, f32 nearZ, f32 farZ);
const ShadowExtents* GetShadowExtents();
MtxPtr GetShadowLightViewMatrix();
MtxPtr GetShadowRotationMatrix();
}

#endif
