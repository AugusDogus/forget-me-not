#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

extern "C" {
s32 ProbeMapJumpSurface(MapWorld*, const Vec*, Vec*, f32, f32);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
void TryStowHeldItem(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
void OnPlayerViewChange(void*);
void* SetAnimationEventTrack(void*, u32);
extern u32 padCopyStatus[];
extern void* gRuntimeState;
extern void* gEraseManager;
extern void* gSceneController;
}

namespace {
struct Status {
    u8 data[0x144];
    s32 primary;
    s32 secondary;
};

struct ActionState {
    u8 data[0x135C];
    Status* status;
    u8 data1360[0x14CC - 0x1360];
    LinkedMapObject actor;
    MapObject object;
};
} // namespace

extern "C" void CheckPlayerMovementTransitions(ActionState* self) {
    if (Field<u32>(self, 0x1384) & 0x800) {
        return;
    }
    if (TryEnterPlayerConditionState(self, self->status->secondary ? 0x1F : 0x21, 0x1B,
                    self->status->secondary ? 0x23 : 0x25, self->status->secondary ? 0x1C : 0x1E,
                    self->status->secondary ? 0x1C : 0x1E, 0x1B, 0x1B)) {
        return;
    }
    Vec start, direction, offset, point;
    Vec* position = &Field<Vec>(self, 0x4C);
    Vec heading = Field<Vec>(self, 0x58);
    switch (ProbeMapJumpSurface(gMapWorld, position, &heading, 1.0f, 0.785398163f)) {
    case 0:
    case 1:
        CopyVector(&start, position);
        CopyVector(&direction, &Field<Vec>(self, 0x58));
        PSVECScale(&direction, &offset, 2.0f);
        PSVECAdd(&start, &offset, &point);
        self->object.ConfigureFixed();
        self->object.CopySettings(&self->actor);
        self->object.kind = Field<s32>(self, 0x64);
        self->object.transformed = false;
        CopyVector(&self->object.position, &point);
        self->object.transformed = false;
        CopyVector(&self->object.heading, &direction);
        if (!self->object.CheckPosition()) {
            self->object.Attach();
            SetAnimationEventTrack(self->data + 0xC4, 0);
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
    if ((buttons & 0x200) && self->status->primary) {
        TryStowHeldItem(self, 7);
        return;
    }
    if (buttons & 0x400) {
        if (!self->status->primary && !self->status->secondary) {
            ChangePlayerState(self, 3);
        } else if (!self->status->secondary) {
            TryStowHeldItem(self, 4);
        }
        return;
    }
    if ((buttons & 0x10) && Field<s32>(gSceneController, 0x68) == 1) {
        if (Field<s32>(self, 0x64) != 1 || !Field<u8>(gRuntimeState, 0x3F1)) {
            OnPlayerViewChange(gEraseManager);
            ChangePlayerState(self, 2);
        }
        return;
    }
    if ((buttons & 0x2000000) && !self->status->primary && !self->status->secondary) {
        s32 room = Field<s32>(self, 0x64);
        if (room == 1 && gMapWorld->CameraRegion(room, position) < 0) {
            ChangePlayerState(self, 0x2B);
            return;
        }
        ChangePlayerState(self, 0x2E);
    }
}
