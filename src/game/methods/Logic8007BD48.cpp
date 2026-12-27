#include "game/ActorModel.h"
#include "game/Camera.h"

struct MotionRequest {
    MotionRequest() : actor(0x1D) {}

    s32 field00[3];
    s32 actor;
    s32 field10[4];
};

struct MotionSelector {};
struct MotionStep;

#ifdef AWL_HOST
#include "game/ResidentSlot.h"
typedef ResidentPlayback ActorPlayback;
typedef ResidentSlot ResidentVisual;
#else
struct ActorPlayback {
    u8 state[0x108];
};

struct ResidentVisual {
    u32 field00;
    s32 id, variant;
    bool active;
    u32 field10;
    ActorModel* model;
    u8 field18[0x54 - 0x18];
    ActorPlayback playback;
    bool locked;
    u8 field15D[2];
    bool alternateDraw;
};
#endif

extern "C" {
void BeginShadowShader(s32);
MtxPtr GetCameraView(Camera*);
void EndShadowShader();
bool IsPetActorId(s32);
bool IsCompanionActorId(s32);
bool UsesResidentMotionTable(s32);
const MotionStep* GetActorMotionForChapter(s32, s32);
const MotionStep* SelectActorMotion(MotionRequest*, s32, s32, s32, s32);
const MotionStep* SelectLivestockMotion(MotionRequest*, s32, s32, s32, s32);
const MotionStep* SelectPoultryMotionByKind(MotionRequest*, s32, s32, s32, s32);
const MotionStep* GetVariantMotionEntry(MotionRequest*, s32, s32);
const MotionStep* SelectResidentMotionWithOptions(MotionRequest*, s32, s32, bool, s32, s32);
const MotionStep* SelectResidentMotionForVariant(MotionRequest*, s32, s32, s32);
const MotionStep* SelectDogMotionForState(MotionSelector*, s32, s32);
const MotionStep* SelectCatMotionForState(MotionSelector*, s32, s32);
const MotionStep* SelectDarActorMotion(MotionSelector*);
void PlayActorMotionSequence(ResidentVisual*, const MotionStep*);
void PlayActorMotionSequenceAtSpeed(ResidentVisual*, const MotionStep*, f32);
void SetMotionSequenceSpeed(ActorPlayback*, f32);
f32 GetCharacterLookAtAngle(s32);
#ifdef AWL_HOST
u8 GetCharacterLookAtJoint(s32, s32);
#else
s32 GetCharacterLookAtJoint(s32, s32);
#endif

void DrawActorDisplay(ResidentVisual* self) {
    if (self->alternateDraw) {
        BeginShadowShader(1);
    }
#ifdef AWL_HOST
    self->resources.model->Draw(GetCameraView(gCamera), 0);
#else
    self->model->Draw(GetCameraView(gCamera), 0);
#endif
    if (self->alternateDraw) {
        EndShadowShader();
    }
}

void PlayActorStateMotion(ResidentVisual* self, s32 actor, s32 motion, s32 first, s32 second) {
    if (self->id != 0 && self->locked)
        return;
    if (self->variant != -1) {
        MotionRequest request;
        PlayActorMotionSequence(self, SelectResidentMotionForVariant(&request, actor, motion, self->variant));
    } else if (UsesResidentMotionTable(self->id)) {
        bool alternate = first || second;
        MotionRequest request;
        PlayActorMotionSequence(self, SelectResidentMotionWithOptions(&request, actor, motion, alternate, 0, 0));
    } else if (IsPetActorId(actor)) {
        MotionSelector selector;
        PlayActorMotionSequence(self, SelectDogMotionForState(&selector, motion, 0));
    } else if (IsCompanionActorId(actor)) {
        MotionSelector selector;
        PlayActorMotionSequence(self, SelectCatMotionForState(&selector, motion, 0));
    } else if (self->id < 39) {
        MotionRequest request;
        PlayActorMotionSequence(self, SelectActorMotion(&request, actor, motion, first, second));
    }
}

void PlayActorStateMotionAtSpeed(ResidentVisual* self, s32 actor, s32 motion, s32 first, s32 second, f32 speed) {
    PlayActorStateMotion(self, actor, motion, first, second);
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayLivestockStateMotionAtSpeed(ResidentVisual* self, s32 actor, s32 motion, s32 kind, f32 speed) {
    MotionRequest request;
    PlayActorMotionSequence(self, SelectLivestockMotion(&request, actor, motion, kind, 0));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayBirdStateMotionAtSpeed(ResidentVisual* self, s32 actor, s32 motion, s32 kind, s32 option, f32 speed) {
    MotionRequest request;
    PlayActorMotionSequence(self, SelectPoultryMotionByKind(&request, actor, motion, kind, option));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayResidentVisualMotion(ResidentVisual* self, s32 actor, s32 motion, s32 kind, s32 flag, s32 option) {
    if (self->id != 0 && self->locked)
        return;
    if (self->variant != -1) {
        MotionRequest request;
        PlayActorMotionSequence(self, SelectResidentMotionForVariant(&request, actor, motion, self->variant));
    } else {
        MotionRequest request;
        PlayActorMotionSequence(self, SelectResidentMotionWithOptions(&request, actor, motion, flag != 0, kind, option));
    }
}

void PlayBaseResidentStateMotionAtSpeed(ResidentVisual* self, s32 actor, s32 motion, s32 kind, s32 flag, s32 option,
                 f32 speed) {
    if (self->id != 0 && self->locked)
        return;
    MotionRequest request;
    PlayActorMotionSequenceAtSpeed(self, SelectResidentMotionWithOptions(&request, actor, motion, flag != 0, kind, option), speed);
}

void PlayActor37DefaultMotionAtSpeed(ResidentVisual* self, f32 speed) {
    MotionSelector selector;
    PlayActorMotionSequence(self, SelectDarActorMotion(&selector));
    SetMotionSequenceSpeed(&self->playback, speed);
}

static inline void SelectMotion(ResidentVisual* self, s32 actor, s32 variant, s32 motion) {
    if (variant == -1) {
        PlayActorMotionSequence(self, GetActorMotionForChapter(actor, motion));
    } else {
        MotionRequest request;
        PlayActorMotionSequence(self, GetVariantMotionEntry(&request, variant, motion));
    }
}

void PlayIndexedActorMotion(ResidentVisual* self, s32 actor, s32 variant, s32 motion) {
    SelectMotion(self, actor, variant, motion);
}

void PlayIndexedActorMotionAtSpeed(ResidentVisual* self, s32 actor, s32 variant, s32 motion, f32 speed) {
    SelectMotion(self, actor, variant, motion);
    SetMotionSequenceSpeed(&self->playback, speed);
}

void AimActorDisplayAtTarget(ResidentVisual* self, const Vec* target, f32 blend) {
    f32 degrees = GetCharacterLookAtAngle(self->id);
    s32 index = GetCharacterLookAtJoint(self->id, self->variant);
#ifdef AWL_HOST
    self->resources.model->LookAt(NULL, target, index, degrees, blend);
#else
    self->model->LookAt(NULL, target, index, degrees, blend);
#endif
}
}
