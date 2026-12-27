#include "game/AnimalAction.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/ScreenEffect.h"

namespace {
struct Mount {
    u8 field00[0x30];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    u8 field64[0x6C];
    AnimalType* animal;
    s32 mode;
    u8* model;
    u8 fieldDC[0x18];
    f32 slope;
    u8 fieldF8[0xF0];
    void* view;
    f32 targetSpeed;
    f32 speed;
    f32 difference;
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

struct MountInput {
    u8 field00[0x20];
    f32 x;
    f32 y;
};

struct AnimationLookup {};
} // namespace

extern "C" {
double atan2(double, double);
extern void* gRuntimeState;
extern void* gEventManager;
extern void* gSoundManager;
extern void* gSceneController;
extern MountCamera* gFieldView;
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

void SetActorPosition(void*, const Vec*);
s32 SelectPlayerActionMotion(const AnimationLookup*, s32, s32, s32, s32, s32, s32);
void SetChildInterestFlags(RoomActors*, s32);
void PlayHorseActionMotion(void*, s32, u8);
void PlayHorseActionMotionAtSpeed(void*, s32, u8, f32);
void SetActorDisplayHeldModel(void*, s32);
void SetLivestockModelTextureFrame(void*, s32, s32);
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
void SetAnimationEventTrack(void*, s32);
void ChangeMotionSequence(void*, s32);
void SetMotionSequenceSpeed(void*, f32);

void UpdateHorseReverse(Mount* self) {
    DrainHorseRidingEnergy(self->animal, self->speed);
    self->targetSpeed = -2.0f;
    self->difference = self->targetSpeed - self->speed;
    UpdateHorseReverseSpeed(self, 0);
    SetMotionSequenceSpeed(self->model + 0x54, self->speed / 1.5f);
    SetMotionSequenceSpeed(Field<void*>(gRuntimeState, 0x3E8), self->speed / 1.5f);
}

void CheckHorseReverseStop(Mount* self) {
    if (GetRidingSpeedInput(self) > 0) {
        SetHorseState(self, 13);
        return;
    }
    u32 minimum = lbl_80346F58;
    u32 threshold = minimum + NextRandom() % (lbl_80346F5C - minimum + 1);
    if (GetHorseControlPercent(self->animal, 1) < threshold) {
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
    if (camera->active) {
        camera->angle = heading;
    }
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void ResolveMountedHorseTurn(Mount* self) {
    s32 turn = GetRidingTurnInput(self);
    if (turn != 2) {
        u32 minimum = lbl_80346F60;
        u32 threshold = minimum + NextRandom() % (lbl_80346F64 - minimum + 1);
        if (GetHorseControlPercent(self->animal, 1) >= threshold) {
            self->turn = turn;
        } else {
            AnimalAction action;
            if (ShouldReverseHorseTurn(self->animal, &action)) {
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
        if (GetHorseControlPercent(self->animal, 1) >= threshold) {
            SetHorseState(self, 13);
        }
    }
}

static inline void PlayRider(AnimationLookup clip, s32 animation) {
    void* rider = gRuntimeState;
    ChangeMotionSequence(Field<void*>(rider, 0x3E8), SelectPlayerActionMotion(&clip, animation, 53, 0, 0, 4, 0));
}

static inline void Idle(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
    SetLivestockModelTextureFrame(self->model, self->animal->kind, 0);
}

void EnterMountedIdle(Mount* self) {
    Field<s32>(self->model, 0x58) = 0;
    SetActorDisplayHeldModel(self->model, Field<s32>(self->view, 0x28));
    Idle(self);
    PlayRider(lbl_80349138, 78);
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
    StartItemMotion(&self->motion, &self->position);
    SetJumpVelocity(&self->motion, &self->direction, 0.22f);
    self->jump = SetJumpArcForDistance(&self->motion, 2.0f);
    PlayHorseActionMotionAtSpeed(self->model, 3, self->animal->Sick(), 6.6f);
    PlayRider(lbl_8034913C, 82);
    PlaySoundEffect(gSoundManager, 242, 0);
    SetChildInterestFlags(roomActors, 10);
}

void UpdateMountedJump(Mount* self) {
    StepItemMotionToGround(&self->motion);
    SetActorPosition(self->placement, &self->motion);
    Vec position = self->position;
    position.y = gMapWorld->GroundHeight(&position);
    MountCamera* const camera = gFieldView;
    camera->position = position;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

static inline void ResetRider(Mount* self, const AnimationLookup& clip) {
    void* rider = gRuntimeState;
    const AnimationLookup& lookup = AnimationLookup(clip);
    ChangeMotionSequence(Field<void*>(rider, 0x3E8), SelectPlayerActionMotion(&lookup, 78, 53, 0, 0, 4, 0));
    Idle(self);
    SetAnimationEventTrack(Field<void*>(self->model, 0x90), 0);
}

void PauseRidingForScene(Mount* self) {
    ResetRider(self, lbl_8034914C);
}

void ResumeRidingAfterScene(Mount* self) {
    if (static_cast<u8>(Field<s32>(Field<void*>(gSceneController, 0x4C), 4) == 1) != 1) {
        SetHorseState(self, 13);
        self->velocity = origin;
        self->slope = 0.0f;
    }
}

void PauseRidingForEvent(Mount* self) {
    ResetRider(self, lbl_80349150);
}

void ResumeRidingAfterEvent(Mount* self) {
    void* state = gEventManager;
    u8 idle = 0;
    if (Field<s32>(state, 0x680) == -1 && Field<s32>(state, 0x58C) == 0) {
        idle = 1;
    }
    if (idle) {
        PlayRider(lbl_80349154, 79);
        SetHorseState(self, 13);
        self->velocity = origin;
        self->slope = 0.0f;
    }
}
}
