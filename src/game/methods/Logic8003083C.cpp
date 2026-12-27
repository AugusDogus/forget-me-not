#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldView.h"
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
typedef PlayerActor PlayerMovement;
typedef FieldView PlayerCamera;
#define PLAYER_YAW(camera) ((camera)->settings.rotation.y)
#else
#define PLAYER_YAW(camera) ((camera)->yaw)
struct PlayerMovement {
    u8 data00[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 data68[0x136C - 0x68];
    f32 targetSpeed;
    f32 speed;
    Vec stick;
};

struct PlayerCamera {
    u8 data00[0x1C];
    f32 yaw;
    u8 data20[0x98 - 0x20];
    u8 enabled;

    void SetYaw(f32 value) {
        if (enabled) {
            yaw = value;
        }
    }
};

#endif

struct PlayerInput {
    u32 held;
    u32 field04;
    u32 pressed;
    u8 data0C[0x18 - 0xC];
    s8 x;
    s8 y;
};

extern "C" {
double atan2(double, double);
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
s32 SetActorPosition(void*, Vec*);
#endif
u8 FindLinkedMapObjectContact(MapWorld*, s32*, Vec*, Vec*, s32*, const Vec*, const Vec*);
s32 UpdatePlayerRegionCamera(s32, Vec*);
void StopPlayerMovement(void*, s32);
void UpdateFieldCameraPointPlane(PlayerCamera*, Vec*);
u8 TryStartMatchingEvent(void*, s32, s32, s32);
void OnPlayerViewChange(void*);
extern const f32 lbl_8034A188; // Turn rate in degrees per unit of movement.
extern PlayerInput padCopyStatus;
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern void* gEraseManager;
#ifndef AWL_HOST
extern void* gEventManager;
extern PlayerCamera* gFieldView;
#endif
}

static inline PlayerCamera* CurrentCamera() {
    return gFieldView;
}

static inline MapWorld* World() {
    return gMapWorld;
}

static inline u8 CanUpdate() {
#ifdef AWL_HOST
    return gEventManager->script.Idle();
#else
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    return ready;
#endif
}

extern "C" f32 UpdatePlayerMovement(PlayerMovement* self, s32* outTarget, s32* outMode, Vec* outPoint,
                           Vec* outHeading) {
    if (!CanUpdate()) {
        if (outTarget) {
            *outTarget = 0;
        }
        if (outMode) {
            *outMode = 7;
        }
        if (outPoint) {
            *outPoint = origin;
        }
        if (outHeading) {
            *outHeading = origin;
        }
        return 0.0f;
    }

    const f32 maxSpeed = 0.03f * 6.0f;
    MapWorld* world = World();
    Mtx rotation;
    Mtx facing;
    Vec stick;
    Vec next;
    Vec component;
    stick.x = padCopyStatus.x;
    stick.y = 0.0f;
    stick.z = -padCopyStatus.y;
    if (0.0f != stick.x || 0.0f != stick.z) {
        f32 magnitude = PSVECSquareMag(&stick);
        PSVECNormalize(&stick, &stick);
        if (magnitude >= 4678.55957f) {
            self->targetSpeed = maxSpeed;
        } else if (magnitude >= 1049.76f) {
            self->targetSpeed = (0.03f * 3.0f);
        } else {
            self->targetSpeed = 0.06f;
        }
        self->stick = stick;
        PlayerCamera* camera = gFieldView;
        Vec heading;
        f32 angle = atan2(stick.x, stick.z);
        PSMTXRotRad(facing, 'y', angle + PLAYER_YAW(camera));
        PSMTXMultVec(facing, &unitZ, &heading);
        self->direction = heading;
    } else {
        self->targetSpeed = 0.0f;
        stick = self->stick;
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
    f32 ratio;
    if (self->speed <= 0.0f) {
        ratio = 0.0f;
    } else if (self->speed >= maxSpeed) {
        ratio = 1.0f;
    } else {
        ratio = self->speed / maxSpeed;
    }
    PSVECScale(&stick, &stick, self->speed);
    Vec* position = &self->position;
    const f32 radians = 0.017453292f;
    PlayerCamera* camera = CurrentCamera();
    f32 angle = radians * (stick.x * lbl_8034A188);
    next = *position;
    component = stick;
    component.z = 0.0f;
    PSMTXRotRad(rotation, 'y', angle + PLAYER_YAW(camera));
    PSMTXMultVec(rotation, &component, &component);
    PSVECAdd(&next, &component, &next);
    component = stick;
    component.x = 0.0f;
    PSMTXRotRad(rotation, 'y', PLAYER_YAW(camera) - radians * (stick.x * lbl_8034A188));
    camera->SetYaw(PLAYER_YAW(camera) - radians * (stick.x * lbl_8034A188));
    PSMTXMultVec(rotation, &component, &component);
    PSVECAdd(&next, &component, &next);

    Vec previous = *position;
    Vec point;
    Vec heading;
    s32 target;
    s32 mode;
    if (!FindLinkedMapObjectContact(world, &target, &point, &heading, &mode, position, &next)) {
        target = 0;
        mode = 7;
        point = next;
        heading = self->direction;
    }
#ifdef AWL_HOST
    self->linked.Move(&next, position, &next);
    SetActorPosition(self, &next);
#else
    Field<MapObjectBase>(self, 0x14CC).Move(&next, position, &next);
    SetActorPosition(&Field<u8>(self, 0x30), &next);
#endif
    if (outTarget) {
        *outTarget = target;
    }
    if (outMode) {
        *outMode = mode;
    }
    if (outPoint) {
        *outPoint = point;
    }
    if (outHeading) {
        *outHeading = heading;
    }

    if (world->SetTriggerPath(self->room, &previous, &next) && self->room == 1) {
        u32 i;
        void* triggers = gEventManager;
        for (i = 0; i < 2; ++i) {
            if (world->Triggered(i) && TryStartMatchingEvent(triggers, 3, i, 0)) {
                StopPlayerMovement(self, 1);
                break;
            }
        }
    }
#ifdef AWL_HOST
    if ((padCopyStatus.pressed & 0x01000000) && !gRuntimeState->field3F1) {
#else
    if ((padCopyStatus.pressed & 0x01000000) && !Field<u8>(gRuntimeState, 0x3F1)) {
#endif
        camera->SetYaw(atan2(-self->direction.x, -self->direction.z));
        OnPlayerViewChange(gEraseManager);
    }
    UpdatePlayerRegionCamera(self->room, &next);
    UpdateFieldCameraPointPlane(camera, &next);
    return ratio;
}
