#include "game/ActorModel.h"
#include "game/Geometry.h"

struct OcclusionManager;

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef ResidentResources ResidentSkin;
typedef ResidentSlot ResidentView;
typedef SmallResidentSlot ResidentTextureView;
typedef LargeResidentSlot ResidentFaceView;
#else
struct ResidentSkin {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
};

struct ResidentView {
    u8 field00[0x10];
    ResidentSkin resources;
    u8 field28[0x124 - 0x28];
    u8 face[0x38];
    bool locked;
    bool submit;
    bool testOcclusion;
    bool alternateDraw;
    u8 field160[0x17C - 0x160];
};

struct ResidentTextureView : ResidentView {
    u8 expression[0x18];
};

struct ResidentFaceView : ResidentView {
    u8 expression[0x2C];
};
#endif

extern "C" {
extern OcclusionManager* gOcclusionManager;
f64 atan2(f64, f64);
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);
void ApplyCharacterFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*, TexturePalette*);
void ApplyAnimalEyeTexture(void*, ActorModel*, TexturePalette*);
void ApplyCatFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*);
void RegisterActorShadowDraw(ResidentSkin*);

static inline bool IsVisible(ResidentView* self, const Vec* position, const Vec* low,
                             const Vec* high) {
    Vec minimum, maximum;
    PSVECAdd(position, low, &minimum);
    PSVECAdd(position, high, &maximum);
    Bounds bounds(minimum.x, minimum.y, minimum.z, maximum.x, maximum.y, maximum.z);
    if (self->testOcclusion) {
        if (!AreBoundsVisible(gOcclusionManager, &bounds))
            return false;
    } else {
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds))
            return false;
    }
    self->alternateDraw = IsSphereInShadowView(gOcclusionManager, &bounds.center, bounds.radius);
    return true;
}

static inline void UpdatePose(ResidentView* self, const Vec* position, const Vec* heading,
                              f32 pitch) {
    f32 yaw = atan2(heading->x, heading->z);
    self->resources.model->Pose()->SetEuler(pitch, 57.29578f * yaw, 0.0f);
    self->resources.model->Pose()->SetTranslation(position->x, position->y, position->z);
    self->resources.model->Update();
}

bool UpdateResidentModelPose(ResidentView* self, const Vec* position, const Vec* heading, const Vec* low,
                 const Vec* high, f32 pitch) {
    if (low->x <= high->x && !IsVisible(self, position, low, high))
        return false;
    UpdatePose(self, position, heading, pitch);
    ApplyCharacterFaceTextures(&self->face, self->resources.model, self->resources.eyes, self->resources.mouth, self->resources.base);
    if (self->alternateDraw && self->submit) {
        RegisterActorShadowDraw(&self->resources);
    }
    return true;
}

bool UpdateAnimalModelPose(ResidentTextureView* self, const Vec* position, const Vec* heading, const Vec* low,
                 const Vec* high, f32 pitch) {
    if (IsVisible(self, position, low, high)) {
        UpdatePose(self, position, heading, pitch);
        ApplyAnimalEyeTexture(&self->expression, self->resources.model, self->resources.eyes);
        RegisterActorShadowDraw(&self->resources);
        return true;
    }
    return false;
}

bool UpdateCatModelPose(ResidentFaceView* self, const Vec* position, const Vec* heading, const Vec* low,
                 const Vec* high, f32 pitch) {
    if (IsVisible(self, position, low, high)) {
        UpdatePose(self, position, heading, pitch);
        ApplyCatFaceTextures(&self->expression, self->resources.model, self->resources.eyes, self->resources.mouth);
        RegisterActorShadowDraw(&self->resources);
        return true;
    }
    return false;
}

bool UpdateStoredResidentModelPose(ResidentView* self, const Vec* position, const Vec* heading, const Vec* low,
                 const Vec* high, f32 pitch) {
    if (IsVisible(self, position, low, high)) {
        UpdatePose(self, position, heading, pitch);
        RegisterActorShadowDraw(&self->resources);
        return true;
    }
    return false;
}
}
