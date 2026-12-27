#include "dolphin/mtx.h"
#include "game/ActorSpeed.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"

extern "C" {
f64 atan2(f64, f64);
void PlayDogActionMotionAtSpeed(ResidentSlot*, s32, f32, s32);
void SetOrbitCameraAnglesFromEye(OrbitCamera*, f32, f32);
bool StepOrbitCameraYawFromEye(OrbitCamera*, f32, f32);
f32 WrapAngleRadians(f32);
void StartEventActorPath(Cast::Actor*, f32);

static inline void SetHeading(Cast::Actor* self) {
    self->turn.eye = self->position;
    RecomputeCameraOrbit(self->turn);
    SetOrbitCameraAnglesFromEye(&self->turn, 0.0f, atan2(self->direction.x, self->direction.z));
}

void SetEventActorHeading(Cast::Actor* self, f32 angle) {
    SetHeading(self);
    Cast::Turn& turn = self->turn;
    turn.angle = WrapAngleRadians(angle);
    turn.speed = 0.0f;
    StepOrbitCameraYawFromEye(&turn, turn.angle, turn.speed);
    turn.rotation.x = WrapAngleRadians(turn.rotation.x);
    turn.rotation.y = WrapAngleRadians(turn.rotation.y);
    Vec direction;
    GetOrbitCameraDirection(&turn, &direction);
    self->Enter(1);
    self->direction = direction;
    SetHeading(self);
    turn.angle = WrapAngleRadians(turn.rotation.y);
    turn.speed = 0.0f;
}

bool AppendEventActorWaypoint(Cast::Actor* self, const Vec* point) {
    self->path.Reset();
    if (self->waypointCount >= 8) return false;
    self->pathData[self->waypointCount++] = *point;
    return true;
}

void StartEventActorPathWithSpeedId(Cast::Actor* self, s32 id) {
    StartEventActorPath(self, ActorSpeed(id).Get());
}

void StartEventActorTurn(Cast::Actor* self, f32 angle, f32 step) {
    SetHeading(self);
    self->turn.angle = WrapAngleRadians(angle);
    self->turn.speed = step;
    self->Enter(3);
}

void PlayDefaultEventDogMotion(Cast::Actor* self, s32 clip, f32 rate) {
    bool saved = self->UnlockMotion();
    PlayDogActionMotionAtSpeed(self->model, clip, rate, 0);
    self->RestoreMotionLock(saved);
}
}
#else
struct EventHeading {
    Vec eye;
    const Vec* target;
    Vec center;
    Vec offset;
    f32 distance;
    Vec rotation;
    u8 field38[0xC];
};

struct EventModel {
    u8 field00[0x15C];
    u8 field15C;
};

struct EventCharacter {
    u8 field00[0x4C];
    Vec position;
    Vec direction;
    u8 field64[0xD4 - 0x64];
    EventModel* model;
    f32 speed;
    u8 fieldDC[0xF4 - 0xDC];
    u8 path[0x164 - 0xF4];
    Vec points[8];
    u8 count;
    EventHeading heading;
    f32 angle;
    f32 step;
    s32 mode;
};

extern "C" {
f64 atan2(f64, f64);
void PlayDogActionMotionAtSpeed(EventModel*, s32, f32, s32);
f32 GetEventActorYaw(const EventCharacter*);
void EnterEventActorState(EventCharacter*, s32);
void GetOrbitCameraDirection(EventHeading*, Vec*);
void SetOrbitCameraAnglesFromEye(EventHeading*, f32, f32);
bool StepOrbitCameraYawFromEye(EventHeading*, f32, f32);
f32 WrapAngleRadians(f32);
void RecomputeCameraOrbit(EventHeading*);
void ResetWaypointPath(void*);

static inline void SetHeading(EventCharacter* self) {
    self->heading.eye.x = self->position.x;
    self->heading.eye.y = self->position.y;
    self->heading.eye.z = self->position.z;
    RecomputeCameraOrbit(&self->heading);
    SetOrbitCameraAnglesFromEye(&self->heading, 0.0f, atan2(self->direction.x, self->direction.z));
}

void SetEventActorHeading(EventCharacter* self, f32 angle) {
    SetHeading(self);
    self->angle = WrapAngleRadians(angle);
    self->step = 0.0f;
    StepOrbitCameraYawFromEye(&self->heading, self->angle, self->step);
    self->heading.rotation.x = WrapAngleRadians(self->heading.rotation.x);
    self->heading.rotation.y = WrapAngleRadians(self->heading.rotation.y);

    Vec direction;
    GetOrbitCameraDirection(&self->heading, &direction);
    EnterEventActorState(self, 1);
    self->direction.x = direction.x;
    self->direction.y = direction.y;
    self->direction.z = direction.z;
    SetHeading(self);
    self->angle = WrapAngleRadians(GetEventActorYaw(self));
    self->step = 0.0f;
}

bool AppendEventActorWaypoint(EventCharacter* self, const Vec* point) {
    ResetWaypointPath(self->path);
    if (self->count >= 8) {
        return false;
    }
    Vec& target = self->points[self->count++];
    target.x = point->x;
    target.y = point->y;
    target.z = point->z;
    return true;
}

void StartEventActorPathWithSpeedId(EventCharacter* self, s32 id) {
    ActorSpeed speed(id);
    f32 value = speed.Get();
    if (self->count && self->mode != 2) {
        self->speed = value;
        EnterEventActorState(self, 2);
    }
}

void StartEventActorTurn(EventCharacter* self, f32 angle, f32 step) {
    SetHeading(self);
    self->angle = WrapAngleRadians(angle);
    self->step = step;
    EnterEventActorState(self, 3);
}

void PlayDefaultEventDogMotion(EventCharacter* self, s32 clip, f32 rate) {
    u8 saved = self->model->field15C;
    self->model->field15C = 0;
    PlayDogActionMotionAtSpeed(self->model, clip, rate, 0);
    self->model->field15C = saved;
}
}
#endif
