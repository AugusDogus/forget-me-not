#include "game/Field.h"
#include "game/Item.h"
#include "game/states/ObjectSyosakuState.h"
#include "dolphin/mtx.h"
#include "game/DisplayObject.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

extern "C" {
f32 UpdatePlayerMovement(void*, void*, void*, s32, s32);
void SetChildInfluenceFromHeldItem(void*, s32);
void AwardToolGroupPoints(void*, s32);
void IncrementToolUseCount(void*, s32);
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
s32 GetPlayerExpression(void*);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(s32, s32);
void SetMotionSequenceSpeed(s32, f32);
extern void* gEventManager;
}

namespace {
struct SyosakuStatus {
    u8 data[0x144];
    s32 primary;
    s32 secondary;

    s32 Primary() const {
        return primary;
    }

    s32 Secondary() const {
        return secondary;
    }
};

inline void SetMotion(void* self, s32 motion) {
    PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), motion, 0x35,
                Field<SyosakuStatus*>(self, 0x135C)->Primary(),
                Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 4,
                30.0f * Field<f32>(self, 0x1370) / 1.5f);
}
} // namespace

extern "C" {
void BeginFailedPlayerMilking(ObjectSyosakuState* self) {
    SyosakuStatus* status = Field<SyosakuStatus*>(self, 0x135C);
    s32 item = status->Primary();
    if (static_cast<s32>(itemTable[item].category) == 5) {
        AwardPlayerActionSkillPoints(status, 0xF, item, Field<s32>(self, 0x138C), 0);
        status = Field<SyosakuStatus*>(self, 0x135C);
        AwardToolGroupPoints(status, status->Primary());
        status = Field<SyosakuStatus*>(self, 0x135C);
        IncrementToolUseCount(status, status->Primary());
    } else {
        AwardPlayerActionSkillPoints(status, 0x13, item, Field<s32>(self, 0x138C), 0);
    }
    SetChildInfluenceFromHeldItem(self, Field<SyosakuStatus*>(self, 0x135C)->Primary());
    PlayPlayerActionMotion(Field<s32>(self, 0xBC), 0x31, Field<s32>(self, 0x138C),
                Field<SyosakuStatus*>(self, 0x135C)->Primary(),
                Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 4);
}

void UpdatePlayerLocomotion(u8* self, StateEvent*) {
    if (!(Field<s32>(self, 0x1384) & 0x800)) {
        f32 speed = UpdatePlayerMovement(self, self + 0x14AC, self + 0x14B4, 0, 0);
        if (speed == 0.0f) {
            bool idle =
                Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
            if (idle) {
                SetMotion(self, 0);
            }
            SetMotionSequenceSpeed(Field<s32>(self, 0xBC) + 0x54, 1.0f);
        } else if (speed == 1.0f) {
            SetMotion(self, 3);
        } else {
            SetMotion(self, 2);
        }
        SetActorDisplayExpression(Field<s32>(self, 0xBC), GetPlayerExpression(Field<void*>(self, 0x135C)));
    }
}

void PSMTXTrans(Mtx, f32, f32, f32);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void CheckPlayerMovementTransitions(void*);
void SetChildInterestFlags(void*, u32);
void StepItemMotionToGround(void*);
s32 TryStartEventIfAllowed(void*, s32, s32, s32);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
extern const f32 lbl_8034A250;

void UpdatePlayerItemFlight(u8* self, StateEvent*) {
    ++Field<s32>(self, 0x1368);
    StepItemMotionToGround(self + 0x1460);
    Mtx matrix;
    Vec position = Field<Vec>(self, 0x1460);
    PSMTXTrans(matrix, position.x, position.y, position.z);
    Field<GplInstance*>(self, 0x1454)->SetMatrix(matrix);
}

void StartPlayerFoodInteraction(ObjectSyosakuState* self) {
    Vec position = Field<Vec>(self, 0x4C);
    TryStartEventIfAllowed(gEventManager, 0x192, position.x >= 0.0f ? 0 : 1, 0);
    SetChildInterestFlags(roomActors, 6);
}

s32 HandlePlayerItemTransferReply(ObjectSyosakuState* self, StateEvent* event) {
    if (static_cast<s32>(event->field00) == Field<s32>(Field<void*>(self, 0x14), 4)) {
        return 3;
    }
    if (event->kind == 0x1C) {
        AdvancePlayerState(self);
        return 0;
    }
    if (event->kind == 0x1B) {
        gClock->running = true;
        ChangePlayerState(self, 0);
        return 0;
    }
    return 3;
}

void CheckPlayerIdleTransition(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54) || !RequiresMotionCompletion(Field<s32>(self, 0xBC) + 0x54)) {
        if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54) ||
            UpdatePlayerMovement(self, NULL, NULL, 0, 0) != lbl_8034A250) {
            ChangePlayerState(self, 1);
            return;
        }
        CheckPlayerMovementTransitions(self);
    }
}
}
