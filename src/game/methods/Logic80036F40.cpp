#include "game/VectorMath.h"
#include "game/PlayerDirections.inl"
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/states/ObjectSyosakuState.h"

struct SyosakuActionEvent;

extern "C" {
f64 atan2(f64, f64);
s32 SetActorPosition(void*, Vec*);
f32 UpdatePlayerMovement(ObjectSyosakuState*, s32*, s32*, Vec*, Vec*);
void UpdateCommandSlotIcon(void*, s32, s32);
s32 SendActorMessage(SyosakuActionEvent*);
void RefreshPlayerHeldItemModel(ObjectSyosakuState*);
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void SetPlayerActionSkillGroup(void*, s32, s32);
void SetActorDisplayHeldItem(void*, void*);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
extern u32 padCopyStatus[];
extern void* gRuntimeState;
extern void* gSaveGame;
extern SceneController* gSceneController;
}

struct SyosakuActionEvent {
    s32 sender;
    s32 kind;
    void* payload;
    s32 value;
    s32 target;
    s32 group;
    s32 room;
    s32 mask;
    Vec position;
    f32 range;

    SyosakuActionEvent(s32 to, s32 from, s32 type = 0x1C, void* data = NULL)
        : sender(from), kind(type), payload(data), value(0), target(to), group(-1), room(-1),
          mask(0), position(origin), range(0.0f) {}

    virtual ~SyosakuActionEvent() {}
};

static inline s32 SendActionEvent(ObjectSyosakuState* self) {
    SyosakuActionEvent event(Field<s32>(self, 0x1388), Field<s32>(Field<u8*>(self, 0x14), 4));
    return SendActorMessage(&event);
}

extern "C" {
void FinishPlayerSceneEntry(ObjectSyosakuState* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return;
    }
    switch (gSceneController->lastScene) {
    case 37:
        if (Field<s32>(gRuntimeState, 0xC) == 0) {
            ChangePlayerState(self, 0xCC);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    case 35:
        ChangePlayerState(self, 0xCE);
        return;
    case 40:
        if (Field<s32>(gRuntimeState, 0x20) == 0) {
            ChangePlayerState(self, 0xCE);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    case 38:
        ChangePlayerState(self, 0xD9);
        return;
    case 29:
        if (Field<u8>(gSaveGame, 0x14D35) != 0) {
            ChangePlayerState(self, 0xE1);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    default:
        if (Field<u8>(gRuntimeState, 0x3F2) != 0) {
            ChangePlayerState(self, 0x12);
            return;
        }
        if (roomActors->FirstMode7()) {
            ChangePlayerState(self, 0xB0);
            return;
        }
        ChangePlayerState(self, 0);
        break;
    }
}

void SignalFailedPlayerMilking(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendActionEvent(self);
        AdvancePlayerState(self);
    }
}

void RequestPlayerRecordChange(ObjectSyosakuState* self, StateEvent*) {
    SendActionEvent(self);
    AdvancePlayerState(self);
}

void SignalPlayerItemLanding(ObjectSyosakuState* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) < Field<f32>(self, 0x1494)) {
        return;
    }
    SendActionEvent(self);
    AdvancePlayerState(self);
}

void InsertHeldMusicRecord(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        s32 result = SendActionEvent(self);
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        Field<s32>(Field<u8*>(self, 0x135C), 0x144) = 0;
        RefreshPlayerHeldItemModel(self);
        if (result == 0) {
            AdvancePlayerState(self);
            return;
        }
        gClock->running = true;
        ChangePlayerState(self, 0);
    }
}

void FinishPlayerRecordReturn(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendActionEvent(self);
        gClock->running = true;
        ChangePlayerState(self, 0);
    }
}

void CompletePlayerCropToolAction(ObjectSyosakuState* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 30) {
        SendActionEvent(self);
        SetPlayerActionSkillGroup(Field<u8*>(self, 0x135C), 0, 0);
        AdvancePlayerState(self);
    }
}

void RequestPlayerBoxItem(ObjectSyosakuState* self, StateEvent*) {
    SendActionEvent(self);
    RefreshPlayerHeldItemModel(self);
    SetActorDisplayHeldItem(Field<u8*>(self, 0xBC), Field<u8*>(self, 0x1454));
    AdvancePlayerState(self);
}

void FinishEmptyHandedPickup(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendActionEvent(self);
        gClock->running = true;
        ChangePlayerState(self, 0);
    }
}

void FinishMountedPlayerIdle(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendActionEvent(self);
        ChangePlayerState(self, 0x12);
    }
}
}

struct TargetState : ObjectSyosakuState {
    u8 reserved[0x14AC - sizeof(ObjectSyosakuState)];
    s32 target;
    s32 previous;
    s32 mode;
    f32 distance;
    f32 angle;
};

struct ActionPose {
    Vec position;
    Vec heading;
    s32 mode;
};

static inline s32 SendPose(TargetState* self, s32 type) {
    ActionPose pose;
    pose.mode = self->mode;
    CopyVector(&pose.position, &Field<Vec>(self, 0x4C));
    CopyVector(&pose.heading, &Field<Vec>(self, 0x58));
    SyosakuActionEvent event(self->target, Field<s32>(Field<u8*>(self, 0x14), 4), type, &pose);
    return SendActorMessage(&event);
}

static inline void UpdateOffset(TargetState* self, const Vec* position, const Vec* target,
                                const Vec* facing) {
    Vec delta;
    PSVECSubtract(position, target, &delta);
    delta.y = 0.0f;
    self->distance = SquareRoot(PSVECSquareMag(&delta));
    f32 angle = atan2(facing->x, facing->z);
    self->angle = static_cast<f32>(atan2(delta.x, delta.z)) - angle;
}

static inline void StopAction(TargetState* self) {
    Field<s32>(self, 0x128) = 0;
    UpdateCommandSlotIcon(self->data + 0xDC, 0, 0);
    ChangePlayerState(self, 1);
}

static inline void CancelTarget(ObjectSyosakuState* self, s32 target) {
    SyosakuActionEvent event(target, Field<s32>(Field<u8*>(self, 0x14), 4), 0x1B);
    SendActorMessage(&event);
}

extern "C" {
void TryStartLivestockGuide(TargetState* self, StateEvent*) {
    Vec position = Field<Vec>(self, 0x4C);
    Vec target, facing;
    f32 speed = UpdatePlayerMovement(self, &self->target, &self->mode, &target, &facing);
    SetActorPosition(self->data + 0x30, &position);
    if (speed == 0.0f || self->target == 0) {
        ChangePlayerState(self, 1);
        return;
    }
    if (Field<s32>(self, 0x1368) >= 30) {
        UpdateOffset(self, &position, &target, &facing);
        if (SendPose(self, 0x17) == 0) {
            Field<s32>(self, 0x1388) = self->target;
            AdvancePlayerState(self);
        }
    }
}

void SendLivestockGuidePose(TargetState* self, StateEvent*) {
    bool changed = self->target && self->previous && self->target != self->previous;
    if (changed) {
        CancelTarget(self, self->previous);
    }
    self->previous = self->target;
    if (self->target == 0) {
        StopAction(self);
        CancelTarget(self, Field<s32>(self, 0x1388));
        return;
    }
    switch (self->mode) {
    case 1:
    case 2:
        break;
    case 0:
        if (++Field<s32>(self, 0x1368) > 0) {
            StopAction(self);
            return;
        }
        break;
    }
    if (SendPose(self, 0x2C) != 0) {
        StopAction(self);
    }
}

void UpdatePlayerGuidingPosition(TargetState* self, StateEvent*) {
    s32 previous = self->target;
    Vec target, facing;
    Vec* currentPosition = &Field<Vec>(self, 0x4C);
    Vec position = *currentPosition;
    Vec heading = Field<Vec>(self, 0x58);
    Vec nextPosition;
    f32 speed = UpdatePlayerMovement(self, &self->target, &self->mode, &target, &facing);
    s32 mode = self->mode;
    bool changed = self->target && self->previous && self->target != self->previous;
    if (changed) {
        UpdateOffset(self, &position, &target, &facing);
    }
    if (padCopyStatus[0] & 0x100) {
        Field<s32>(self, 0x128) = 0x68;
        UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x68);
        if (self->target == 0) {
            SetActorPosition(self->data + 0x30, &position);
            CopyVector(&Field<Vec>(self, 0x58), &heading);
            self->target = previous;
        }
    } else {
        Field<s32>(self, 0x128) = 0x67;
        UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x67);
    }
    if (speed != 0.0f && self->target != 0) {
        switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            Mtx rotation;
            PSMTXRotRad(rotation, 'y', self->angle);
            PSMTXMultVec(rotation, &facing, &nextPosition);
            PSVECScale(&nextPosition, &nextPosition, self->distance);
            PSVECAdd(&target, &nextPosition, &nextPosition);
            Field<LinkedMapObject>(self, 0x14CC)
                .Move(&nextPosition, currentPosition, &nextPosition);
            SetActorPosition(self->data + 0x30, &nextPosition);
            break;
        }
    }
}
}
