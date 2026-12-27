#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RideAnimal.h"
#include "game/Scene.h"
#else
#include "game/AnimalAction.h"
#endif
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/ScreenEffect.h"

namespace {
#ifdef AWL_HOST
typedef RideAnimal Mount;
typedef Horse AnimalType;
typedef FieldView MountCamera;
#else
struct Mount {
    u8 field00[0x30];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    u8 field64[0x6C];
    AnimalType* data;
    s32 mode;
    u8* model;
    u8 fieldDC[0x18];
    f32 slope;
    u8 fieldF8[0xF0];
    void* view;
    f32 targetSpeed;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    AnimalAction action;
    u8 field214[0x22C - 0x214];
    s32 turn;
    Vec motion;
    u8 field23C[0x28];
    f32 jump;
};

struct MountCamera {
    Vec position;
    u8 field0C[0x10];
    f32 angle;
    u8 field20[0x78];
    u8 active;
};
#endif

struct MountInput {
    u8 field00[0x20];
    f32 x;
    f32 y;
};

struct AnimationLookup {};
} // namespace

extern "C" {
double atan2(double, double);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gEventManager;
#endif
extern void* gSoundManager;
#ifndef AWL_HOST
extern void* gSceneController;
extern MountCamera* gFieldView;
#endif
extern MountInput padCopyStatus;
extern AnimationLookup lbl_80349138;
extern AnimationLookup lbl_8034913C;
extern AnimationLookup lbl_8034914C;
extern AnimationLookup lbl_80349150;
extern AnimationLookup lbl_80349154;
extern u32 lbl_80346F58;
extern u32 lbl_80346F5C;
extern u32 lbl_80346F60;
extern u32 lbl_80346F64;
extern u32 lbl_80346F68;
extern u32 lbl_80346F6C;

#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, const Vec*);
#else
void SetActorPosition(void*, const Vec*);
s32 SelectPlayerActionMotion(const AnimationLookup*, s32, s32, s32, s32, s32, s32);
#endif
void SetChildInterestFlags(RoomActors*, s32);
void PlayHorseActionMotion(void*, s32, u8);
void PlayHorseActionMotionAtSpeed(void*, s32, u8, f32);
#ifdef AWL_HOST
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
#else
void SetActorDisplayHeldModel(void*, s32);
void SetLivestockModelTextureFrame(void*, s32, s32);
#endif
void RefreshFieldCameraPlane(MountCamera*);
void AdjustFieldCameraForTerrain(MountCamera*);
void SetHorseState(Mount*, s32);
f32 UpdateHorseReverseSpeed(Mount*, s32);
s32 GetRidingSpeedInput(Mount*);
s32 GetRidingTurnInput(Mount*);
f32 UpdateMountedMovement(Mount*);
u8 ShouldReverseHorseTurn(AnimalType*, AnimalAction*);
u32 GetHorseControlPercent(AnimalType*, s32);
void DrainHorseRidingEnergy(AnimalType*, f32);
void StartItemMotion(Vec*, const Vec*);
void StepItemMotionToGround(Vec*);
void SetJumpVelocity(Vec*, const Vec*, f32);
f32 SetJumpArcForDistance(Vec*, f32);
void PlaySoundEffect(void*, s32, s32);
#ifndef AWL_HOST
void SetAnimationEventTrack(void*, s32);
void ChangeMotionSequence(void*, s32);
void SetMotionSequenceSpeed(void*, f32);
#endif

void UpdateHorseReverse(Mount* self) {
    DrainHorseRidingEnergy(self->data, self->speed);
    self->targetSpeed = -2.0f;
    self->acceleration = self->targetSpeed - self->speed;
    UpdateHorseReverseSpeed(self, 0);
#ifdef AWL_HOST
    SetMotionSequenceSpeed(&self->model->playback, self->speed / 1.5f);
    SetMotionSequenceSpeed(self->view->field3E8, self->speed / 1.5f);
#else
    SetMotionSequenceSpeed(self->model + 0x54, self->speed / 1.5f);
    SetMotionSequenceSpeed(Field<void*>(gRuntimeState, 0x3E8), self->speed / 1.5f);
#endif
}

void CheckHorseReverseStop(Mount* self) {
    if (GetRidingSpeedInput(self) > 0) {
        SetHorseState(self, 13);
        return;
    }
    u32 minimum = lbl_80346F58;
    u32 threshold = minimum + NextRandom() % (lbl_80346F5C - minimum + 1);
    if (GetHorseControlPercent(self->data, 1) < threshold) {
        SetHorseState(self, 13);
    }
}

void UpdateMountedHorseTurn(Mount* self) {
    f32 angle = atan2(self->direction.x, self->direction.z);
    if (self->turn != 1) {
        angle -= 0.02094395f;
    } else {
        angle += 0.02094395f;
    }
    Mtx rotation;
    Vec direction;
    PSMTXRotRad(rotation, 'y', angle);
    PSMTXMultVec(rotation, &unitZ, &direction);
    self->direction = direction;
    MountCamera* camera = gFieldView;
    f32 heading = atan2(-direction.x, -direction.z);
#ifdef AWL_HOST
    camera->SetYaw(heading);
#else
    if (camera->active) {
        camera->angle = heading;
    }
#endif
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void ResolveMountedHorseTurn(Mount* self) {
    s32 turn = GetRidingTurnInput(self);
    if (turn != 2) {
        u32 minimum = lbl_80346F60;
        u32 threshold = minimum + NextRandom() % (lbl_80346F64 - minimum + 1);
        if (GetHorseControlPercent(self->data, 1) >= threshold) {
            self->turn = turn;
        } else {
            AnimalAction action;
            if (ShouldReverseHorseTurn(self->data, &action)) {
                if (turn != 1) {
                    self->turn = 1;
                } else {
                    self->turn = 0;
                }
            } else {
                SetHorseState(self, 13);
            }
        }
    } else {
        u32 minimum = lbl_80346F68;
        u32 threshold = minimum + NextRandom() % (lbl_80346F6C - minimum + 1);
        if (GetHorseControlPercent(self->data, 1) >= threshold) {
            SetHorseState(self, 13);
        }
    }
}

#ifndef AWL_HOST
static inline void PlayRider(AnimationLookup clip, s32 animation) {
    void* rider = gRuntimeState;
    ChangeMotionSequence(Field<void*>(rider, 0x3E8), SelectPlayerActionMotion(&clip, animation, 53, 0, 0, 4, 0));
}
#endif

static inline void Idle(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
}

void EnterMountedIdle(Mount* self) {
#ifdef AWL_HOST
    self->model->playback.first = NULL;
    SetActorDisplayHeldModel(self->model, self->view->field3E4);
#else
    Field<s32>(self->model, 0x58) = 0;
    SetActorDisplayHeldModel(self->model, Field<s32>(self->view, 0x28));
#endif
    Idle(self);
#ifdef AWL_HOST
    self->SetRiderMotion(78);
#else
    PlayRider(lbl_80349138, 78);
#endif
    self->velocity = origin;
}

void CheckMountedIdleInput(Mount* self) {
    GetRidingTurnInput(self);
    GetRidingSpeedInput(self);
    if (static_cast<u8>(gScreenEffects->fade.IsFading()) != 1) {
        UpdateMountedMovement(self);
        f32 x = padCopyStatus.x;
        f32 y = padCopyStatus.y;
        if (0.0f != x || 0.0f != y) {
            SetHorseState(self, 10);
        }
    }
}

void StartMountedJump(Mount* self) {
#ifdef AWL_HOST
    StartItemMotion(&self->motion.position, &self->position);
    SetJumpVelocity(&self->motion.position, &self->direction, 0.22f);
    self->jump = SetJumpArcForDistance(&self->motion.position, 2.0f);
#else
    StartItemMotion(&self->motion, &self->position);
    SetJumpVelocity(&self->motion, &self->direction, 0.22f);
    self->jump = SetJumpArcForDistance(&self->motion, 2.0f);
#endif
    PlayHorseActionMotionAtSpeed(self->model, 3, self->data->Sick(), 6.6f);
#ifdef AWL_HOST
    self->SetRiderMotion(82);
#else
    PlayRider(lbl_8034913C, 82);
#endif
    PlaySoundEffect(gSoundManager, 242, 0);
    SetChildInterestFlags(roomActors, 10);
}

void UpdateMountedJump(Mount* self) {
#ifdef AWL_HOST
    StepItemMotionToGround(&self->motion.position);
    SetActorPosition(self, &self->motion.position);
#else
    StepItemMotionToGround(&self->motion);
    SetActorPosition(self->placement, &self->motion);
#endif
    Vec position = self->position;
    position.y = gMapWorld->GroundHeight(&position);
    MountCamera* const camera = gFieldView;
#ifdef AWL_HOST
    camera->settings.position = position;
#else
    camera->position = position;
#endif
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

static inline void ResetRider(Mount* self, const AnimationLookup& clip) {
#ifdef AWL_HOST
    self->SetRiderMotion(78);
    Idle(self);
    SetAnimationEventTrack(&self->transform, NULL);
#else
    void* rider = gRuntimeState;
    const AnimationLookup& lookup = AnimationLookup(clip);
    ChangeMotionSequence(Field<void*>(rider, 0x3E8), SelectPlayerActionMotion(&lookup, 78, 53, 0, 0, 4, 0));
    Idle(self);
    SetAnimationEventTrack(Field<void*>(self->model, 0x90), 0);
#endif
}

void PauseRidingForScene(Mount* self) {
    ResetRider(self, lbl_8034914C);
}

void ResumeRidingAfterScene(Mount* self) {
#ifdef AWL_HOST
    if (gSceneController->current->id != 1) {
#else
    if (static_cast<u8>(Field<s32>(Field<void*>(gSceneController, 0x4C), 4) == 1) != 1) {
#endif
        SetHorseState(self, 13);
        self->velocity = origin;
        self->slope = 0.0f;
    }
}

void PauseRidingForEvent(Mount* self) {
    ResetRider(self, lbl_80349150);
}

void ResumeRidingAfterEvent(Mount* self) {
#ifdef AWL_HOST
    if (gEventManager->script.Idle()) {
#else
    void* state = gEventManager;
    u8 idle = 0;
    if (Field<s32>(state, 0x680) == -1 && Field<s32>(state, 0x58C) == 0) {
        idle = 1;
    }
    if (idle) {
#endif
#ifdef AWL_HOST
        self->SetRiderMotion(79);
#else
        PlayRider(lbl_80349154, 79);
#endif
        SetHorseState(self, 13);
        self->velocity = origin;
        self->slope = 0.0f;
    }
}
}
