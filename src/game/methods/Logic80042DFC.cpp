#include "game/PlayerFields.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/Scene.h"
#endif

extern "C" {
s32 ProbeMapJumpSurface(MapWorld*, const Vec*, Vec*, f32, f32);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
#ifdef AWL_HOST
void TryStowHeldItem(PlayerActor*);
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
s32 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
#else
void TryStowHeldItem(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
void* SetAnimationEventTrack(void*, u32);
extern void* gRuntimeState;
extern void* gSceneController;
#endif
void OnPlayerViewChange(void*);
extern u32 padCopyStatus[];
extern void* gEraseManager;
}

#ifdef AWL_HOST
typedef PlayerActor MovementPlayer;
#else
namespace {
struct Status {
    u8 data[0x144];
    s32 item;
    s32 carried;
};

struct MovementPlayer {
    u8 data[0x135C];
    Status* status;
    u8 data1360[0x14CC - 0x1360];
    LinkedMapObject linked;
    MapObject object;
};
} // namespace
#endif

extern "C" void CheckPlayerMovementTransitions(MovementPlayer* self) {
    if (PLAYER_FIELD(self, events, u32, 0x1384) & 0x800) {
        return;
    }
    if (TryEnterPlayerConditionState(self, self->status->carried ? 0x1F : 0x21, 0x1B,
                    self->status->carried ? 0x23 : 0x25, self->status->carried ? 0x1C : 0x1E,
                    self->status->carried ? 0x1C : 0x1E, 0x1B, 0x1B)) {
        return;
    }
    Vec start, direction, offset, point;
    Vec* position = &PLAYER_FIELD(self, position, Vec, 0x4C);
    Vec heading = PLAYER_FIELD(self, direction, Vec, 0x58);
    switch (ProbeMapJumpSurface(gMapWorld, position, &heading, 1.0f, 0.785398163f)) {
    case 0:
    case 1:
        CopyVector(&start, position);
        CopyVector(&direction, &PLAYER_FIELD(self, direction, Vec, 0x58));
        PSVECScale(&direction, &offset, 2.0f);
        PSVECAdd(&start, &offset, &point);
        self->object.ConfigureFixed();
        self->object.CopySettings(&self->linked);
        self->object.kind = PLAYER_FIELD(self, room, s32, 0x64);
        self->object.transformed = false;
        CopyVector(&self->object.position, &point);
        self->object.transformed = false;
        CopyVector(&self->object.heading, &direction);
        if (!self->object.CheckPosition()) {
            self->object.Attach();
#ifdef AWL_HOST
            SetAnimationEventTrack(&self->motion, NULL);
#else
            SetAnimationEventTrack(self->data + 0xC4, 0);
#endif
            ChangePlayerState(self, 0x18);
            return;
        }
        break;
    }
    u32 buttons = padCopyStatus[2];
    if (buttons & 0x1000) {
        StopPlayerMovement(self, 1);
        ChangePlayerState(self, 0x27);
        return;
    }
    if ((buttons & 0x200) && self->status->item) {
#ifdef AWL_HOST
        TryStowHeldItem(self);
#else
        TryStowHeldItem(self, 7);
#endif
        return;
    }
    if (buttons & 0x400) {
        if (!self->status->item && !self->status->carried) {
            ChangePlayerState(self, 3);
        } else if (!self->status->carried) {
#ifdef AWL_HOST
            TryStowHeldItem(self);
#else
            TryStowHeldItem(self, 4);
#endif
        }
        return;
    }
#ifdef AWL_HOST
    if ((buttons & 0x10) && gSceneController->currentMode == 1) {
        if (self->room != 1 || !gRuntimeState->field3F1) {
#else
    if ((buttons & 0x10) && Field<s32>(gSceneController, 0x68) == 1) {
        if (PLAYER_FIELD(self, room, s32, 0x64) != 1 || !Field<u8>(gRuntimeState, 0x3F1)) {
#endif
            OnPlayerViewChange(gEraseManager);
            ChangePlayerState(self, 2);
        }
        return;
    }
    if ((buttons & 0x2000000) && !self->status->item && !self->status->carried) {
        s32 room = PLAYER_FIELD(self, room, s32, 0x64);
        if (room == 1 && gMapWorld->CameraRegion(room, position) < 0) {
            ChangePlayerState(self, 0x2B);
            return;
        }
        ChangePlayerState(self, 0x2E);
    }
}
