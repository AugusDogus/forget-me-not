#include "game/CameraPreset.h"
#include "game/Directions.h"
#include "game/PlayerFields.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"
#include "game/states/ObjectSyosakuState.h"

struct ActorModel;
struct ItemGroup59;
struct ItemMotion;
struct SyosakuActionEvent;

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/FieldView.h"
#include "game/RuntimeState.h"
typedef ResidentSlot ActorDisplay;
#else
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
#endif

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
#ifdef AWL_HOST
void StepItemMotionToGround(Vec*);
#else
void StepItemMotionToGround(ItemMotion*);
#endif
void SetJumpVelocity(void*, const void*, f32);
f32 SetJumpArcForDistance(void*, f32);
s32 PlaySoundEffect(void*, s32, s32);
u8 IsCurrentMotionFinished(const void*);
#ifndef AWL_HOST
extern ActorPose* gRuntimeState;
#endif
extern void* gSoundManager;
#ifndef AWL_HOST
extern FieldView* gFieldView;
#endif
}

namespace {
#ifdef AWL_HOST
inline void StartAction(u8* self, s32 action) {
    PlayerActor& player = Player(self);
    SetActorPosition(player, &gRuntimeState->start);
    player.direction = gRuntimeState->end;
    SetActorDisplayHeldModel(gRuntimeState->field3BC, player.display->resources.model);
    PlayPlayerActionMotion(player.display, action, 0x35, 0, 0, 4);
    player.timer = 0;
    SetDefaultPlayerActionMask(self, 1);
}
#else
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
#endif
} // namespace

#ifdef AWL_HOST
static inline s32 SendActionEvent(ObjectSyosakuState* self) {
    PlayerActor& player = Player(self);
    return FieldEvent(player.target, 0x1C, player.id).Send();
}
#else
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
#endif

extern "C" {
f32 ComputeDistanceSquareRoot(f32 value) {
    return SquareRoot(value);
}

void BeginPlayerJump(u8* self) {
#ifdef AWL_HOST
    PlayerActor& player = Player(self);
    StartItemMotion(&player.start, &player.position);
    SetJumpVelocity(&player.start, &player.direction, 0.18f);
    player.duration = SetJumpArcForDistance(&player.start, 2.0f);
    PlayPlayerActionMotionAtSpeed(player.display, 5, 0x35, player.status->item, player.status->carried, 4,
                                  2.0f * (48.0f / player.duration));
    PlaySoundEffect(gSoundManager, 0xF2, 0);
    SetPlayerActionMaskForCarriedActor(self, player.status->carried, 8);
#else
    StartItemMotion(self + 0x1460, self + 0x4C);
    SetJumpVelocity(self + 0x1460, self + 0x58, 0.18f);
    Field<f32>(self, 0x1494) = SetJumpArcForDistance(self + 0x1460, 2.0f);
    PlayPlayerActionMotionAtSpeed(Field<ActorDisplay*>(self, 0xBC), 5, 0x35,
                                  Field<SyosakuStatus*>(self, 0x135C)->Item(),
                                  Field<SyosakuStatus*>(self, 0x135C)->Carried(), 4,
                                  2.0f * (48.0f / Field<f32>(self, 0x1494)));
    PlaySoundEffect(gSoundManager, 0xF2, 0);
    SetPlayerActionMaskForCarriedActor(self, Field<SyosakuStatus*>(self, 0x135C)->Carried(), 8);
#endif
}
}

#ifndef AWL_HOST
inline void FieldView::SetYaw(f32 yaw) {
    if (enabled) {
        settings.rotation.y = yaw;
    }
}
#endif

extern "C" {
void UpdatePlayerJump(u8* self, StateEvent*) {
#ifdef AWL_HOST
    PlayerActor& player = Player(self);
    StepItemMotionToGround(&player.start);
    SetActorPosition(player, &player.start);
#else
    StepItemMotionToGround(&Field<ItemMotion>(self, 0x1460));
    SetActorPosition(Field<ItemGroup59>(self, 0x30), self + 0x1460);
#endif
    Vec position = PLAYER_FIELD(self, position, Vec, 0x4C);
    position.y = gMapWorld->GroundHeight(&position);
    FieldView* view = gFieldView;
    Vec movement;
    PSVECScale(&PLAYER_FIELD(self, stick, Vec, 0x1374), &movement, 0.18f);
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
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        ChangePlayerState(self, 0x12);
        SendActionEvent(self);
        PLAYER_FIELD(self, flag145C, u8, 0x145C) = 1;
    }
}
}
