#include "game/CameraPreset.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"
#include "game/states/ObjectSyosakuState.h"

struct ActorModel;
struct ItemGroup59;
struct ItemMotion;
struct SyosakuActionEvent;

struct ActorDisplay {
    u8 data[0x14];
    ActorModel* model;
};

struct FieldView {
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled;

    void SetYaw(f32 yaw);
};

struct ActorPose {
    u8 data[0x3BC];
    ActorDisplay* horse;
    Vec position;
    Vec heading;
};

extern "C" {
s32 SetActorPosition(ItemGroup59&, const void*);
s32 SendActorMessage(SyosakuActionEvent*);
s32 ChangePlayerState(ObjectSyosakuState*, s32);
void SetDefaultPlayerActionMask(void*, u8);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void PlayPlayerActionMotion(ActorDisplay*, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(ActorDisplay*, s32, s32, s32, s32, s32, f32);
void SetActorDisplayHeldModel(ActorDisplay*, ActorModel*);
void RefreshFieldCameraPlane(FieldView*);
void AdjustFieldCameraForTerrain(FieldView*);
ItemMotion* StartItemMotion(void*, const void*);
void StepItemMotionToGround(ItemMotion*);
void SetJumpVelocity(void*, const void*, f32);
f32 SetJumpArcForDistance(void*, f32);
s32 PlaySoundEffect(void*, s32, s32);
u8 IsCurrentMotionFinished(const void*);
extern ActorPose* gRuntimeState;
extern void* gSoundManager;
extern FieldView* gFieldView;
}

namespace {
struct SyosakuStatus {
    u8 data[0x144];
    s32 item;
    s32 carried;

    s32 Item() const {
        return item;
    }

    s32 Carried() const {
        return carried;
    }
};

inline void StartAction(u8* self, s32 action) {
    SetActorPosition(Field<ItemGroup59>(self, 0x30), &gRuntimeState->position);
    CopyVector(&Field<Vec>(self, 0x58), &gRuntimeState->heading);
    SetActorDisplayHeldModel(gRuntimeState->horse, Field<ActorDisplay*>(self, 0xBC)->model);
    PlayPlayerActionMotion(Field<ActorDisplay*>(self, 0xBC), action, 0x35, 0, 0, 4);
    Field<s32>(self, 0x1368) = 0;
    SetDefaultPlayerActionMask(self, 1);
}
} // namespace

struct SyosakuActionEvent {
    s32 sender;
    s32 kind;
    void* data;
    s32 state;
    s32 target;
    s32 group;
    s32 room;
    s32 mask;
    Vec position;
    f32 range;

    SyosakuActionEvent(s32 to, s32 from, s32 type = 0x1C, void* payload = NULL)
        : sender(from), kind(type), data(payload), state(0), target(to), group(-1), room(-1),
          mask(0), position(origin), range(0.0f) {}

    virtual ~SyosakuActionEvent() {}
};

static inline s32 SendActionEvent(ObjectSyosakuState* self) {
    SyosakuActionEvent event(Field<s32>(self, 0x1388), Field<s32>(Field<void*>(self, 0x14), 4));
    return SendActorMessage(&event);
}

extern "C" {
f32 ComputeDistanceSquareRoot(f32 value) {
    return SquareRoot(value);
}

void BeginPlayerJump(u8* self) {
    StartItemMotion(self + 0x1460, self + 0x4C);
    SetJumpVelocity(self + 0x1460, self + 0x58, 0.18f);
    Field<f32>(self, 0x1494) = SetJumpArcForDistance(self + 0x1460, 2.0f);
    PlayPlayerActionMotionAtSpeed(Field<ActorDisplay*>(self, 0xBC), 5, 0x35,
                                  Field<SyosakuStatus*>(self, 0x135C)->Item(),
                                  Field<SyosakuStatus*>(self, 0x135C)->Carried(), 4,
                                  2.0f * (48.0f / Field<f32>(self, 0x1494)));
    PlaySoundEffect(gSoundManager, 0xF2, 0);
    SetPlayerActionMaskForCarriedActor(self, Field<SyosakuStatus*>(self, 0x135C)->Carried(), 8);
}
}

inline void FieldView::SetYaw(f32 yaw) {
    if (enabled) {
        settings.rotation.y = yaw;
    }
}

extern "C" {
void UpdatePlayerJump(u8* self, StateEvent*) {
    StepItemMotionToGround(&Field<ItemMotion>(self, 0x1460));
    SetActorPosition(Field<ItemGroup59>(self, 0x30), self + 0x1460);
    Vec position = Field<Vec>(self, 0x4C);
    position.y = gMapWorld->GroundHeight(&position);
    FieldView* view = gFieldView;
    Vec movement;
    PSVECScale(&Field<Vec>(self, 0x1374), &movement, 0.18f);
    f32 yaw = view->settings.rotation.y - 0.017453292f * (4.0f * movement.x);
    view->SetYaw(yaw);
    CopyVector(&view->settings.position, &position);
    RefreshFieldCameraPlane(view);
    AdjustFieldCameraForTerrain(view);
}

void BeginPlayerMountFromRight(u8* self) {
    StartAction(self, 0x4A);
}

void BeginPlayerMountFromLeft(u8* self) {
    StartAction(self, 0x4B);
}

void FinishPlayerMount(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        ChangePlayerState(self, 0x12);
        SendActionEvent(self);
        Field<u8>(self, 0x145C) = 1;
    }
}
}
