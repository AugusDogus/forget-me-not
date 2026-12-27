#include "game/CameraFrustum.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SkyTasks.h"
#endif

extern "C" {

#ifndef AWL_HOST
extern u32 visibilityMap;

bool HasVisibilityMap() { return visibilityMap != 0; }

void SetOcclusionActive(void* self, u8 value) { Field<u8>(self, 0x4C) = value; }
#endif

#ifdef AWL_HOST
u8 IsSkySampleReady(const SkySample* self) { return self->ready; }
#else
u8 IsSkySampleReady(const void* self) { return Field<u8>(self, 0x18); }
#endif

const Vec* GetCameraFrustumCorners(const CameraFrustum* frustum) {
    return frustum->corners;
}

} // extern "C"
