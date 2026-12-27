#include "game/Directions.h"
#include "game/MapWorld.h"

static inline void SetVector(Vec& out, const Vec& value) {
    out.x = value.x;
    out.y = value.y;
    out.z = value.z;
}

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool stopped;
    s32 frame;
    s32 duration;

    void Step() {
        PSVECAdd(&velocity, &acceleration, &velocity);
        PSVECAdd(&position, &velocity, &position);
    }

    void ClearAcceleration() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        SetVector(acceleration, zero);
    }

    void ClearVelocity() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        SetVector(velocity, zero);
    }

    void Stop() {
        ClearAcceleration();
        ClearVelocity();
        stopped = true;
    }
};

extern "C" {
void StepItemMotionToGround(ItemMotion* self) {
    self->Step();
    f32 height = gMapWorld->GroundHeight(&self->position);
    if (height > self->position.y) {
        self->position.y = height;
        self->Stop();
    }
}

f32 SetJumpArcForDistance(ItemMotion* self, f32 distance) {
    f32 time = distance / PSVECMag(&self->velocity);
    self->velocity.y = (0.05f * time) / 2.0f;
    return time;
}

void InitFishingArc(ItemMotion* self, const Vec* point, s32 duration) {
    self->stopped = false;
    SetVector(self->position, *point);
    SetVector(self->velocity, origin);
    SetVector(self->acceleration, origin);
    self->acceleration.y = -0.05f;
    self->speed = 0.2f;
    self->frame = 0;
    self->duration = duration;
}

void SetFishingArcVelocity(ItemMotion* self, s32 degrees, f32 time, f32 distance) {
    f32 vertical = (distance - 0.5f * (-0.05f * (time * time))) / time;
    vertical /= distance;
    Mtx rotation;
    PSMTXRotRad(rotation, 'y', 0.017453292f * degrees);
    Vec direction, velocity;
    PSMTXMultVec(rotation, &unitZ, &direction);
    PSVECNormalize(&direction, &direction);
    PSVECScale(&direction, &velocity, distance / time);
    f32 z = velocity.z;
    self->velocity.x = velocity.x;
    self->velocity.y = vertical;
    self->velocity.z = z;
}

void StepTimedFishingArc(ItemMotion* self) {
    if (self->stopped == true) {
        return;
    }
    if (self->frame++ > self->duration) {
        self->frame = 0;
        self->duration = 0;
        self->Stop();
    } else {
        self->Step();
    }
}

void StepFishingCast(ItemMotion* self) {
    if (self->stopped == true) {
        return;
    }
    self->Step();
    Vec point;
    SetVector(point, self->position);
    gMapWorld->ClampFishingPoint(&point, &point);
    if (point.y >= self->position.y && self->velocity.y <= 0.0f) {
        self->position.y = point.y;
        self->Stop();
    }
}
}
