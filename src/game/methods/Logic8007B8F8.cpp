#include "game/ResidentChildModel.h"
#include "game/Geometry.h"

extern "C" {
// One slot for each of the 39 residents and one for animal kind 27.
ResidentChildModelStorage residentChildModels[40];
}

struct MotionSelector {
    u8 field00[0xC];
    s32 mode;
    u8 field10[0x10];

    MotionSelector() : mode(29) {}
};

struct DisplayModel {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    void* animation;
    u8 field20[0x24];
};

struct ActorAnimation {
    u8 data[0xCC];
    ResidentChildModelStorage* childStorage;
};

struct ActorFace {
    u8 field00[0xC];
    void* animation;
    u8 field10[0x28];
};

struct ActorDisplay {
    u32 field00;
    s32 actor, variant;
    bool ready;
    DisplayModel body;
    ActorAnimation animation;
    ActorFace face;
    bool field15C, field15D, checkOcclusion, visible;
};

struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
AnimationBank* GetMotionSlots();
s32 SelectActorMotion(MotionSelector*, s32, s32, s32, s32);
s32 GetVariantMotionEntry(MotionSelector*, s32, s32);
void CreateCharacterModel(DisplayModel*, s32, void*);
void CreateAlternateCharacterModel(DisplayModel*, s32);
f32 GetCharacterModelScale(s32);
void InitializeCharacterFace(ActorFace*, s32);
ActorAnimation* ResetMotionSequence(ActorAnimation*);
void StartModelMotionSequence(ActorAnimation*, ActorModel**, AnimationBank*, s32, ActorFace*);
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);

void InitializeActorDisplay(ActorDisplay* self, s32 actor, s32 variant) {
    MotionSelector motion;
    if (!self->ready) {
        InitializeCharacterFace(&self->face, actor);
        s32 clip;
        if (variant != -1) {
            CreateAlternateCharacterModel(&self->body, variant);
            clip = GetVariantMotionEntry(&motion, variant, 0);
            self->actor = actor;
            self->variant = variant;
        } else {
            CreateCharacterModel(&self->body, actor, NULL);
            clip = SelectActorMotion(&motion, actor, 0, 0, 0);
            self->actor = actor;
            self->variant = -1;
        }
        ResetMotionSequence(&self->animation);
        self->animation.childStorage = &residentChildModels[actor];
        StartModelMotionSequence(&self->animation, &self->body.model, GetMotionSlots(), clip, &self->face);
        self->face.animation = self->body.animation;
        self->body.model->Pose()->flags = 0;
        f32 scale = GetCharacterModelScale(actor);
        self->body.model->Pose()->SetScale(scale, scale, scale);
        self->ready = true;
    }
}

bool CheckActorDisplayVisibility(ActorDisplay* self, const Vec* base, const Vec* minimum, const Vec* maximum) {
    Vec lower, upper;
    PSVECAdd(base, minimum, &lower);
    PSVECAdd(base, maximum, &upper);
    Bounds bounds(lower.x, lower.y, lower.z, upper.x, upper.y, upper.z);
    if (self->checkOcclusion) {
        if (!AreBoundsVisible(gOcclusionManager, &bounds))
            return false;
    } else {
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds))
            return false;
    }
    self->visible = IsSphereInShadowView(gOcclusionManager, &bounds.center, bounds.radius);
    return true;
}
}
