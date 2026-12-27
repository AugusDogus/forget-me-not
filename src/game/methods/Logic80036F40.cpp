#include "game/VectorMath.h"
#include "game/PlayerDirections.inl"
#include "game/PlayerFields.h"
#include "game/MapObject.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/states/ObjectSyosakuState.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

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
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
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
#ifdef AWL_HOST
    SyosakuActionEvent event(Player(self).target, Player(self).id);
#else
    SyosakuActionEvent event(Field<s32>(self, 0x1388), Field<s32>(Field<u8*>(self, 0x14), 4));
#endif
    return SendActorMessage(&event);
}

extern "C" {
void FinishPlayerSceneEntry(ObjectSyosakuState* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return;
    }
    switch (gSceneController->lastScene) {
    case 37:
#ifdef AWL_HOST
        if (gRuntimeState->field0C == 0) {
#else
        if (Field<s32>(gRuntimeState, 0xC) == 0) {
#endif
            ChangePlayerState(self, 0xCC);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    case 35:
        ChangePlayerState(self, 0xCE);
        return;
    case 40:
#ifdef AWL_HOST
        if (gRuntimeState->field20 == 0) {
#else
        if (Field<s32>(gRuntimeState, 0x20) == 0) {
#endif
            ChangePlayerState(self, 0xCE);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    case 38:
        ChangePlayerState(self, 0xD9);
        return;
    case 29:
#ifdef AWL_HOST
        if (gSaveGame->report.active != 0) {
#else
        if (Field<u8>(gSaveGame, 0x14D35) != 0) {
#endif
            ChangePlayerState(self, 0xE1);
            return;
        }
        ChangePlayerState(self, 0);
        return;
    default:
#ifdef AWL_HOST
        if (gRuntimeState->field3F2 != 0) {
#else
        if (Field<u8>(gRuntimeState, 0x3F2) != 0) {
#endif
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
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendActionEvent(self);
        AdvancePlayerState(self);
    }
}

void RequestPlayerRecordChange(ObjectSyosakuState* self, StateEvent*) {
    SendActionEvent(self);
    AdvancePlayerState(self);
}

void SignalPlayerItemLanding(ObjectSyosakuState* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) < PLAYER_FIELD(self, duration, f32, 0x1494)) {
        return;
    }
    SendActionEvent(self);
    AdvancePlayerState(self);
}

void InsertHeldMusicRecord(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        s32 result = SendActionEvent(self);
        ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
#ifdef AWL_HOST
        Player(self).status->item = NoItem;
#else
        Field<s32>(Field<u8*>(self, 0x135C), 0x144) = 0;
#endif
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
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendActionEvent(self);
        gClock->running = true;
        ChangePlayerState(self, 0);
    }
}

void CompletePlayerCropToolAction(ObjectSyosakuState* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 30) {
        SendActionEvent(self);
        SetPlayerActionSkillGroup(PLAYER_FIELD(self, status, u8*, 0x135C), 0, 0);
        AdvancePlayerState(self);
    }
}

void RequestPlayerBoxItem(ObjectSyosakuState* self, StateEvent*) {
    SendActionEvent(self);
    RefreshPlayerHeldItemModel(self);
    SetActorDisplayHeldItem(PLAYER_FIELD(self, display, u8*, 0xBC),
                            PLAYER_FIELD(self, primary, u8*, 0x1454));
    AdvancePlayerState(self);
}

void FinishEmptyHandedPickup(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendActionEvent(self);
        gClock->running = true;
        ChangePlayerState(self, 0);
    }
}

void FinishMountedPlayerIdle(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendActionEvent(self);
        ChangePlayerState(self, 0x12);
    }
}
}

#ifdef AWL_HOST
typedef PlayerActor TargetState;
#else
struct TargetState : ObjectSyosakuState {
    u8 reserved[0x14AC - sizeof(ObjectSyosakuState)];
    s32 guideTarget;
    s32 guidePrevious;
    s32 guideMode;
    f32 guideDistance;
    f32 guideAngle;
};
#endif

struct ActionPose {
    Vec position;
    Vec heading;
    s32 mode;
};

static inline s32 SendPose(TargetState* self, s32 type) {
    ActionPose pose;
    pose.mode = self->guideMode;
#ifdef AWL_HOST
    CopyVector(&pose.position, &self->position);
#else
    CopyVector(&pose.position, &Field<Vec>(self, 0x4C));
#endif
#ifdef AWL_HOST
    CopyVector(&pose.heading, &self->direction);
#else
    CopyVector(&pose.heading, &Field<Vec>(self, 0x58));
#endif
#ifdef AWL_HOST
    SyosakuActionEvent event(self->guideTarget, self->id, type, &pose);
#else
    SyosakuActionEvent event(self->guideTarget, Field<s32>(Field<u8*>(self, 0x14), 4), type, &pose);
#endif
    return SendActorMessage(&event);
}

static inline void UpdateOffset(TargetState* self, const Vec* position, const Vec* target,
                                const Vec* facing) {
    Vec delta;
    PSVECSubtract(position, target, &delta);
    delta.y = 0.0f;
    self->guideDistance = SquareRoot(PSVECSquareMag(&delta));
    f32 angle = atan2(facing->x, facing->z);
    self->guideAngle = static_cast<f32>(atan2(delta.x, delta.z)) - angle;
}

static inline void StopAction(TargetState* self) {
#ifdef AWL_HOST
    self->overlay.slots[0] = 0;
#else
    Field<s32>(self, 0x128) = 0;
#endif
#ifdef AWL_HOST
    UpdateCommandSlotIcon(&self->overlay, 0, 0);
#else
    UpdateCommandSlotIcon(self->data + 0xDC, 0, 0);
#endif
    ChangePlayerState(self, 1);
}

static inline void CancelTarget(TargetState* self, s32 target) {
#ifdef AWL_HOST
    SyosakuActionEvent event(target, self->id, 0x1B);
#else
    SyosakuActionEvent event(target, Field<s32>(Field<u8*>(self, 0x14), 4), 0x1B);
#endif
    SendActorMessage(&event);
}

extern "C" {
void TryStartLivestockGuide(TargetState* self, StateEvent*) {
#ifdef AWL_HOST
    Vec position = self->position;
#else
    Vec position = Field<Vec>(self, 0x4C);
#endif
    Vec target, facing;
    f32 speed = UpdatePlayerMovement(self, &self->guideTarget, &self->guideMode, &target, &facing);
#ifdef AWL_HOST
    SetActorPosition(static_cast<ItemGroup59*>(self), &position);
#else
    SetActorPosition(self->data + 0x30, &position);
#endif
    if (speed == 0.0f || self->guideTarget == 0) {
        ChangePlayerState(self, 1);
        return;
    }
#ifdef AWL_HOST
    if (self->timer >= 30) {
#else
    if (Field<s32>(self, 0x1368) >= 30) {
#endif
        UpdateOffset(self, &position, &target, &facing);
        if (SendPose(self, 0x17) == 0) {
#ifdef AWL_HOST
            self->target = self->guideTarget;
#else
            Field<s32>(self, 0x1388) = self->guideTarget;
#endif
            AdvancePlayerState(self);
        }
    }
}

void SendLivestockGuidePose(TargetState* self, StateEvent*) {
    bool changed = self->guideTarget && self->guidePrevious && self->guideTarget != self->guidePrevious;
    if (changed) {
        CancelTarget(self, self->guidePrevious);
    }
    self->guidePrevious = self->guideTarget;
    if (self->guideTarget == 0) {
        StopAction(self);
#ifdef AWL_HOST
        CancelTarget(self, self->target);
#else
        CancelTarget(self, Field<s32>(self, 0x1388));
#endif
        return;
    }
    switch (self->guideMode) {
    case 1:
    case 2:
        break;
    case 0:
#ifdef AWL_HOST
        if (++self->timer > 0) {
#else
        if (++Field<s32>(self, 0x1368) > 0) {
#endif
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
    s32 previous = self->guideTarget;
    Vec target, facing;
#ifdef AWL_HOST
    Vec* currentPosition = &self->position;
#else
    Vec* currentPosition = &Field<Vec>(self, 0x4C);
#endif
    Vec position = *currentPosition;
#ifdef AWL_HOST
    Vec heading = self->direction;
#else
    Vec heading = Field<Vec>(self, 0x58);
#endif
    Vec nextPosition;
    f32 speed = UpdatePlayerMovement(self, &self->guideTarget, &self->guideMode, &target, &facing);
    s32 mode = self->guideMode;
    bool changed = self->guideTarget && self->guidePrevious && self->guideTarget != self->guidePrevious;
    if (changed) {
        UpdateOffset(self, &position, &target, &facing);
    }
    if (padCopyStatus[0] & 0x100) {
#ifdef AWL_HOST
        self->overlay.slots[0] = 0x68;
#else
        Field<s32>(self, 0x128) = 0x68;
#endif
#ifdef AWL_HOST
        UpdateCommandSlotIcon(&self->overlay, 0, 0x68);
#else
        UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x68);
#endif
        if (self->guideTarget == 0) {
#ifdef AWL_HOST
            SetActorPosition(static_cast<ItemGroup59*>(self), &position);
#else
            SetActorPosition(self->data + 0x30, &position);
#endif
#ifdef AWL_HOST
            CopyVector(&self->direction, &heading);
#else
            CopyVector(&Field<Vec>(self, 0x58), &heading);
#endif
            self->guideTarget = previous;
        }
    } else {
#ifdef AWL_HOST
        self->overlay.slots[0] = 0x67;
#else
        Field<s32>(self, 0x128) = 0x67;
#endif
#ifdef AWL_HOST
        UpdateCommandSlotIcon(&self->overlay, 0, 0x67);
#else
        UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x67);
#endif
    }
    if (speed != 0.0f && self->guideTarget != 0) {
        switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            Mtx rotation;
            PSMTXRotRad(rotation, 'y', self->guideAngle);
            PSMTXMultVec(rotation, &facing, &nextPosition);
            PSVECScale(&nextPosition, &nextPosition, self->guideDistance);
            PSVECAdd(&target, &nextPosition, &nextPosition);
#ifdef AWL_HOST
            self->linked
#else
            Field<LinkedMapObject>(self, 0x14CC)
#endif
                .Move(&nextPosition, currentPosition, &nextPosition);
#ifdef AWL_HOST
            SetActorPosition(static_cast<ItemGroup59*>(self), &nextPosition);
#else
            SetActorPosition(self->data + 0x30, &nextPosition);
#endif
            break;
        }
    }
}
}
