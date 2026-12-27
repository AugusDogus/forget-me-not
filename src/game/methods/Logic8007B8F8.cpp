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

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef ResidentResources DisplayModel;
typedef ResidentPlayback ActorAnimation;
typedef ResidentFace ActorFace;
typedef ResidentSlot ActorDisplay;
typedef const MotionStep* MotionEntry;
#else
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
    s32 id, variant;
    bool active;
    DisplayModel resources;
    ActorAnimation playback;
    ActorFace face;
    bool field15C, field15D, testOcclusion, alternateDraw;
};

typedef s32 MotionEntry;
#endif

struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
AnimationBank* GetMotionSlots();
MotionEntry SelectActorMotion(MotionSelector*, s32, s32, s32, s32);
MotionEntry GetVariantMotionEntry(MotionSelector*, s32, s32);
void CreateCharacterModel(DisplayModel*, s32, void*);
void CreateAlternateCharacterModel(DisplayModel*, s32);
f32 GetCharacterModelScale(s32);
void InitializeCharacterFace(ActorFace*, s32);
ActorAnimation* ResetMotionSequence(ActorAnimation*);
void StartModelMotionSequence(ActorAnimation*, ActorModel**, AnimationBank*, MotionEntry, ActorFace*);
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);

void InitializeActorDisplay(ActorDisplay* self, s32 actor, s32 variant) {
    MotionSelector motion;
    if (!self->active) {
        InitializeCharacterFace(&self->face, actor);
        MotionEntry clip;
        if (variant != -1) {
            CreateAlternateCharacterModel(&self->resources, variant);
            clip = GetVariantMotionEntry(&motion, variant, 0);
            self->id = actor;
            self->variant = variant;
        } else {
            CreateCharacterModel(&self->resources, actor, NULL);
            clip = SelectActorMotion(&motion, actor, 0, 0, 0);
            self->id = actor;
            self->variant = -1;
        }
        ResetMotionSequence(&self->playback);
#ifdef AWL_HOST
        self->SetChildStorage(&residentChildModels[actor]);
#else
        self->playback.childStorage = &residentChildModels[actor];
#endif
        StartModelMotionSequence(&self->playback, &self->resources.model, GetMotionSlots(), clip, &self->face);
        self->face.animation = self->resources.animation;
        self->resources.model->Pose()->flags = 0;
        f32 scale = GetCharacterModelScale(actor);
        self->resources.model->Pose()->SetScale(scale, scale, scale);
        self->active = true;
    }
}

bool CheckActorDisplayVisibility(ActorDisplay* self, const Vec* base, const Vec* minimum, const Vec* maximum) {
    Vec lower, upper;
    PSVECAdd(base, minimum, &lower);
    PSVECAdd(base, maximum, &upper);
    Bounds bounds(lower.x, lower.y, lower.z, upper.x, upper.y, upper.z);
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
}
