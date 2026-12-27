#include "dolphin/types.h"
#include "dolphin/gx/GXStruct.h"
#include "game/DisplayObject.h"
#include "game/Field.h"

struct CameraAngles {
    u8 reserved[0x2C];
    f32 pitch;
    f32 yaw;
};

extern "C" {
bool ComputeOrbitAngleStep(f32*, f32, f32, f32);
void RecomputeOrbitCameraEye(CameraAngles*);
}

static inline void SetAngles(CameraAngles* self, f32 pitch, f32 yaw) {
    self->pitch = pitch;
    self->yaw = yaw;
    RecomputeOrbitCameraEye(self);
}

extern "C" bool StepOrbitCameraYaw(CameraAngles* self, f32 target, f32 step) {
    f32 delta;
    bool done = ComputeOrbitAngleStep(&delta, self->yaw, target, step);
    if (!done) {
        SetAngles(self, self->pitch, self->yaw + delta);
    } else {
        SetAngles(self, self->pitch, target);
    }
    return done;
}

extern "C" {
extern const GXColor lbl_8034AFB8[2];

GXColor* GetEventFadeColor(GXColor* self, s32 index, u8 alpha) {
    const GXColor& color = lbl_8034AFB8[index];
    *self = color;
    self->a = alpha;
    return self;
}
}

#ifndef AWL_HOST
extern "C" void ResetEventItemModel(void* self, s32 index) {
    Field<GplInstance*[]>(self, 0x538)[index]->Initialize();
}
#endif
