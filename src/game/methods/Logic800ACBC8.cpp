#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
typedef RideAnimal Mount;
typedef Horse AnimalType;
#else
namespace {
struct AnimalType {
    u8 field00[0x20];
    virtual s32 Animation();
};

struct AnimalView {
    void* model;
    Vec position;
    Vec direction;
    f32 speed;
};

struct Mount {
    u8 field00[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    AnimalType* data;
    s32 mode;
    void* model;
    u8 fieldDC[0x1C];
    LinkedMapObject linked;
    MapObject object;
    u8 field1E4[4];
    AnimalView* view;
    f32 targetSpeed;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    u8 field204[0x1C];
    u8 moving;
};

struct AnimationLookup {};
} // namespace
#endif

extern "C" {
double atan2(double, double);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gEventManager;
#endif
s32 ProbeMapJumpSurface(MapWorld*, const Vec*, Vec*, f32, f32);
#ifndef AWL_HOST
s32 SelectPlayerActionMotion(AnimationLookup*, s32, s32, s32, s32, s32, s32);
#endif
void SetChildInterestFlags(RoomActors*, s32);
#ifdef AWL_HOST
void PlayHorseActionMotionAtSpeed(AnimalModel*, s32, u8, f32);
#else
void PlayHorseActionMotionAtSpeed(void*, s32, s32, f32);
#endif
s32 GetRidingSpeedInput(Mount*);
f32 GetRidingSteeringAngle(Mount*);
void SetHorseState(Mount*, s32);
f32 UpdateMountedMovement(Mount*);
u32 GetHorseControlPercent(AnimalType*, s32);
f32 CalculateHorseTargetSpeed(AnimalType*, s32, s32, f32);
f32 SmoothHorseRidingSpeed(AnimalType*, s32, s32, f32, f32);
void DrainHorseRidingEnergy(AnimalType*, f32);
#ifdef AWL_HOST
static inline void SetMotion(Mount* self, s32 mode, s32 animation, s32 action) {
    PlayHorseActionMotionAtSpeed(self->model, mode, self->data->Sick(), 30.0f * self->speed / 1.5f);
    self->SetRiderMotion(animation);
    SetMotionSequenceSpeed(self->view->field3E8, self->speed / 1.5f);
    SetChildInterestFlags(roomActors, action);
}
#else
void SetAnimationEventTrack(void*, s32);
s32 GetAnimationEventTrack(s32);
void ChangeMotionSequence(void*, s32);
void SetMotionSequenceSpeed(void*, f32);

static inline void SetMotion(Mount* self, void* rider, AnimationLookup* lookup, s32 mode,
                             s32 animation, s32 action) {
    PlayHorseActionMotionAtSpeed(self->model, mode, self->data->Animation(), 30.0f * self->speed / 1.5f);
    ChangeMotionSequence(Field<void*>(rider, 0x3E8), SelectPlayerActionMotion(lookup, animation, 53, 0, 0, 4, 0));
    SetMotionSequenceSpeed(Field<void*>(rider, 0x3E8), self->speed / 1.5f);
    SetChildInterestFlags(roomActors, action);
}
#endif

void UpdateHorseRiding(Mount* self) {
#ifdef AWL_HOST
    if (!gEventManager->script.Idle()) {
#else
    void* state = gEventManager;
    u8 idle = 0;
    if (Field<s32>(state, 0x680) == -1 && Field<s32>(state, 0x58C) == 0) {
        idle = 1;
    }
    if (!idle) {
#endif
        return;
    }
    DrainHorseRidingEnergy(self->data, self->speed);
    f32 turn = GetHorseControlPercent(self->data, 1) * GetRidingSteeringAngle(self) / 100.0f / 50.0f;
    Mtx rotation;
    Vec direction;
    Vec heading = self->direction;
    f32 angle = atan2(heading.x, heading.z);
    PSMTXRotRad(rotation, 'y', -turn + angle);
    PSMTXMultVec(rotation, &unitZ, &direction);
    self->direction = direction;
#ifdef AWL_HOST
    self->view->end = direction;
#else
    self->view->direction = direction;
#endif

    f32 steering = GetRidingSteeringAngle(self);
    self->targetSpeed = SmoothHorseRidingSpeed(self->data, 1, GetRidingSpeedInput(self), self->speed, steering);
    self->acceleration = self->targetSpeed - self->speed;
#ifdef AWL_HOST
    f32 motion = UpdateMountedMovement(self);
    if (motion == 0.0f) {
        SetMotion(self, 0, 78, 2);
    } else if (motion == 1.0f) {
        SetMotion(self, 2, 81, 10);
        SetAnimationEventTrack(&self->transform, GetAnimationEventTrack(19));
    } else {
        SetMotion(self, 1, 80, 10);
        SetAnimationEventTrack(&self->transform, GetAnimationEventTrack(18));
    }
#else
    void* rider = gRuntimeState;
    AnimationLookup lookup;
    f32 motion = UpdateMountedMovement(self);
    if (0.0f == motion) {
        SetMotion(self, rider, &lookup, 0, 78, 2);
    } else if (1.0f == motion) {
        SetMotion(self, rider, &lookup, 2, 81, 10);
        void* layer = Field<void*>(self->model, 0x90);
        SetAnimationEventTrack(layer, GetAnimationEventTrack(19));
    } else {
        SetMotion(self, rider, &lookup, 1, 80, 10);
        void* layer = Field<void*>(self->model, 0x90);
        SetAnimationEventTrack(layer, GetAnimationEventTrack(18));
    }
#endif
}

void CheckHorseRidingTransitions(Mount* self) {
    Vec* position;
    s32 input = GetRidingSpeedInput(self);
    f32 angle = GetRidingSteeringAngle(self);
    Vec start, direction, offset, point;
    position = &self->position;
    Vec heading = self->direction;
    if (ProbeMapJumpSurface(gMapWorld, position, &heading, 1.0f, 0.785398163f) != 7) {
        CopyVector(&start, position);
        CopyVector(&direction, &self->direction);
        PSVECScale(&direction, &offset, 2.0f);
        PSVECAdd(&start, &offset, &point);
        self->object.ConfigureFixed();
        self->object.CopySettings(&self->linked);
        self->object.kind = self->room;
        self->object.transformed = false;
        CopyVector(&self->object.position, &point);
        self->object.transformed = false;
        CopyVector(&self->object.heading, &direction);
        if (!self->object.CheckPosition()) {
            self->object.Attach();
            SetHorseState(self, 14);
            return;
        }
    }
    if (self->speed < 0.0001f && self->targetSpeed < 0.0001f && !self->moving && input == 0) {
        self->speed = 0.0f;
        SetHorseState(self, 13);
        return;
    }
    if (input < 0 && self->speed > 7.0f) {
        f32 change = CalculateHorseTargetSpeed(self->data, 1, input, angle);
        if (self->speed - f32(__fabs(change)) < -5.0f) {
            SetHorseState(self, 15);
        }
    }
}
}
