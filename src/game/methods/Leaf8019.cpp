#include "game/CameraFrustum.h"
#include "game/Field.h"

extern "C" {

extern u32 visibilityMap;

bool HasVisibilityMap() { return visibilityMap != 0; }

void SetOcclusionActive(void* self, u8 value) { Field<u8>(self, 0x4C) = value; }

u8 IsSkySampleReady(const void* self) { return Field<u8>(self, 0x18); }

const Vec* GetCameraFrustumCorners(const CameraFrustum* frustum) {
    return frustum->corners;
}

} // extern "C"
