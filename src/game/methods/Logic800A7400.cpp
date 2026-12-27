#include "game/Directions.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RideAnimal.h"

typedef RideAnimal Mount;
typedef FieldView MountCamera;
#else
struct AnimalView {
    void* model;
    Vec position;
    Vec direction;
    f32 speed;
};

struct Mount {
    u8 field00[0x30];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x8C];
    f32 slope;
    LinkedMapObject linked;
    u8 field130[0xB8];
    AnimalView* view;
    f32 targetSpeed;
    f32 speed;
    f32 field1F4;
    Vec velocity;
};

struct MountCamera {
    Vec position;
    u8 field0C[0x10];
    f32 angle;
    u8 field20[0x78];
    u8 active;

    static MountCamera* Instance();

    void SetAngle(f32 value) {
        if (active) {
            angle = value;
        }
    }
};
#endif

struct MountInput {
    u8 field00[8];
    u32 flags;
    u8 field0C[0xC];
    s8 x;
    s8 y;
};

extern "C" {
double atan2(double, double);
extern MountInput padCopyStatus;
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
extern MountCamera* gFieldView;
extern void* gEventManager;
void SetActorPosition(void*, Vec*);
#endif
bool TryStartMatchingEvent(void*, s32, u32, s32);
void StopMountedMovement(Mount*);
void UpdatePlayerRegionCamera(s32, const Vec*);
void UpdateFieldCameraPointPlane(MountCamera*, Vec*);
}

#ifndef AWL_HOST
inline MountCamera* MountCamera::Instance() {
    return gFieldView;
}
#endif

extern "C" {
f32 UpdateMountedMovement(Mount* self) {
    Mtx turn;
    Mtx facing;
    Vec move;
    Vec next;
    Vec step;
    Vec direction;
    move.x = padCopyStatus.x;
    move.y = 0.0f;
    move.z = -padCopyStatus.y;
    if (0.0f != move.x || 0.0f != move.z) {
        const f32 maxStickSquared = 72.0f * 72.0f;
        f32 magnitude = PSVECSquareMag(&move);
        PSVECNormalize(&move, &move);
        if (magnitude >= maxStickSquared * 0.7f * 0.7f) {
            self->targetSpeed = 0.3f;
        } else if (magnitude >= maxStickSquared * 0.4f * 0.4f) {
            self->targetSpeed = 0.15f;
        } else {
            self->targetSpeed = 0.1f;
        }
        self->velocity = move;
        MountCamera* camera = MountCamera::Instance();
        f32 angle = atan2(move.x, move.z);
#ifdef AWL_HOST
        PSMTXRotRad(facing, 'y', angle + camera->settings.rotation.y);
#else
        PSMTXRotRad(facing, 'y', angle + camera->angle);
#endif
        PSMTXMultVec(facing, &unitZ, &direction);
        self->direction = direction;
#ifdef AWL_HOST
        self->view->end = direction;
#else
        self->view->direction = direction;
#endif
    } else {
        self->targetSpeed = 0.0f;
        move = self->velocity;
    }
    if (self->speed > self->targetSpeed) {
        self->speed -= 0.03f;
        if (self->speed < 0.0f) {
            self->speed = 0.0f;
        }
    } else if (self->speed < self->targetSpeed) {
        self->speed += 0.03f;
        if (self->speed > self->targetSpeed) {
            self->speed = self->targetSpeed;
        }
    }
    f32 rate;
    if (self->speed <= 0.0f) {
        rate = 0.0f;
    } else if (self->speed >= 0.3f) {
        rate = 1.0f;
    } else {
        rate = self->speed / 0.3f;
    }
    PSVECScale(&move, &move, self->speed);
#ifdef AWL_HOST
    self->view->field3D8 = self->speed;
#else
    self->view->speed = self->speed;
#endif
    const f32 radians = 3.1415927f / 180.0f;
    MountCamera* camera = MountCamera::Instance();
    Vec* current = &self->position;
    next = self->position;
    f32 delta = radians * (4.0f * move.x);
    step = move;
    step.z = 0.0f;
#ifdef AWL_HOST
    PSMTXRotRad(turn, 'y', delta + camera->settings.rotation.y);
#else
    PSMTXRotRad(turn, 'y', delta + camera->angle);
#endif
    PSMTXMultVec(turn, &step, &step);
    PSVECAdd(&next, &step, &next);
    step = move;
    step.x = 0.0f;
#ifdef AWL_HOST
    const f32 yaw = camera->settings.rotation.y - radians * (4.0f * move.x);
    PSMTXRotRad(turn, 'y', yaw);
    camera->SetYaw(yaw);
#else
    PSMTXRotRad(turn, 'y', camera->angle - radians * (4.0f * move.x));
    camera->SetAngle(camera->angle - radians * (4.0f * move.x));
#endif
    PSMTXMultVec(turn, &step, &step);
    PSVECAdd(&next, &step, &next);
    self->linked.Move(&next, current, &next);
    Vec previous = *current;
#ifdef AWL_HOST
    SetActorPosition(self, &next);
    self->view->start = next;
#else
    SetActorPosition(self->placement, &next);
    self->view->position = next;
#endif
    if (0.0f != move.x || 0.0f != move.z) {
        Vec position;
        Vec back;
        Vec front;
        Vec offset = self->direction;
        front = back = position = *current;
        PSVECScale(&offset, &offset, 0.45f);
        PSVECAdd(&front, &offset, &front);
        PSVECSubtract(&back, &offset, &back);
        f32 ahead = gMapWorld->OnGround(&front) ? gMapWorld->GroundHeight(&front) : position.y;
        f32 behind = gMapWorld->OnGround(&back) ? gMapWorld->GroundHeight(&back) : position.y;
        self->slope = atan2(behind - ahead, 1.0);
        position.y = (ahead + behind) / 2.0f;
#ifdef AWL_HOST
        SetActorPosition(self, &position);
#else
        SetActorPosition(self->placement, &position);
#endif
    }
    void* events;
    MapWorld* const world = gMapWorld;
    if (world->SetTriggerPath(self->room, &previous, &next) && self->room == 1) {
        events = gEventManager;
        for (u32 i = 0; i < 2; ++i) {
            if (world->Triggered(i) && TryStartMatchingEvent(events, 3, i, 0)) {
                StopMountedMovement(self);
                break;
            }
        }
    }
    UpdatePlayerRegionCamera(self->room, current);
    if (padCopyStatus.flags & 0x01000000) {
#ifdef AWL_HOST
        camera->SetYaw(atan2(-self->direction.x, -self->direction.z));
#else
        camera->SetAngle(atan2(-self->direction.x, -self->direction.z));
#endif
    }
    UpdateFieldCameraPointPlane(camera, &next);
    return rate;
}
}
