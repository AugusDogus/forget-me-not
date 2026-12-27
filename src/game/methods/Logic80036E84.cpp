#include "game/PlayerFields.h"
#include "game/Item.h"
#include "game/states/ObjectSyosakuState.h"
#include "dolphin/mtx.h"
#include "game/DisplayObject.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#endif

extern "C" {
#ifdef AWL_HOST
f32 UpdatePlayerMovement(PlayerActor*, s32*, s32*, Vec*, Vec*);
void SetChildInfluenceFromHeldItem(void*, s32);
void AwardToolGroupPoints(PlayerStatus*, s32);
void IncrementToolUseCount(PlayerStatus*, s32);
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(ResidentSlot*, s32);
void SetMotionSequenceSpeed(MotionSequence*, f32);
#else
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
#endif
}

namespace {
#ifdef AWL_HOST
inline void SetMotion(void* self, s32 motion) {
    PlayerActor& player = Player(self);
    PlayPlayerActionMotionAtSpeed(player.display, motion, 0x35, player.status->item, player.status->carried,
                                  4, 30.0f * player.speed / 1.5f);
}
#else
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
#endif
} // namespace

extern "C" {
void BeginFailedPlayerMilking(ObjectSyosakuState* self) {
#ifdef AWL_HOST
    PlayerActor& player = Player(self);
    PlayerStatus* status = player.status;
    if (itemTable[status->item].category == 5) {
        AwardPlayerActionSkillPoints(status, 0xF, status->item, player.targetId.kind, 0);
        AwardToolGroupPoints(status, status->item);
        IncrementToolUseCount(status, status->item);
    } else {
        AwardPlayerActionSkillPoints(status, 0x13, status->item, player.targetId.kind, 0);
    }
    SetChildInfluenceFromHeldItem(self, status->item);
    PlayPlayerActionMotion(player.display, 0x31, player.targetId.kind, status->item, status->carried, 4);
#else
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
#endif
}

void UpdatePlayerLocomotion(u8* self, StateEvent*) {
    if (!(PLAYER_FIELD(self, events, s32, 0x1384) & 0x800)) {
#ifdef AWL_HOST
        PlayerActor& player = Player(self);
        f32 speed = UpdatePlayerMovement(&player, &player.guideTarget, &player.guideMode, NULL, NULL);
#else
        f32 speed = UpdatePlayerMovement(self, self + 0x14AC, self + 0x14B4, 0, 0);
#endif
        if (speed == 0.0f) {
#ifdef AWL_HOST
            bool idle = gEventManager->script.Idle();
#else
            bool idle =
                Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
#endif
            if (idle) {
                SetMotion(self, 0);
            }
#ifdef AWL_HOST
            SetMotionSequenceSpeed(&player.display->playback, 1.0f);
#else
            SetMotionSequenceSpeed(Field<s32>(self, 0xBC) + 0x54, 1.0f);
#endif
        } else if (speed == 1.0f) {
            SetMotion(self, 3);
        } else {
            SetMotion(self, 2);
        }
        SetActorDisplayExpression(PLAYER_FIELD(self, display, s32, 0xBC),
                                  GetPlayerExpression(PLAYER_FIELD(self, status, void*, 0x135C)));
    }
}

void PSMTXTrans(Mtx, f32, f32, f32);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void CheckPlayerMovementTransitions(void*);
void SetChildInterestFlags(void*, u32);
void StepItemMotionToGround(void*);
s32 TryStartEventIfAllowed(void*, s32, s32, s32);
#ifdef AWL_HOST
u8 IsCurrentMotionFinished(const MotionSequence*);
s32 RequiresMotionCompletion(const MotionSequence*);
static const f32 lbl_8034A250 = 0.0f;
#else
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
extern const f32 lbl_8034A250;
#endif

void UpdatePlayerItemFlight(u8* self, StateEvent*) {
    ++PLAYER_FIELD(self, timer, s32, 0x1368);
#ifdef AWL_HOST
    StepItemMotionToGround(&Player(self).start);
#else
    StepItemMotionToGround(self + 0x1460);
#endif
    Mtx matrix;
    Vec position = PLAYER_FIELD(self, start, Vec, 0x1460);
    PSMTXTrans(matrix, position.x, position.y, position.z);
    PLAYER_FIELD(self, primary, GplInstance*, 0x1454)->SetMatrix(matrix);
}

void StartPlayerFoodInteraction(ObjectSyosakuState* self) {
    Vec position = PLAYER_FIELD(self, position, Vec, 0x4C);
    TryStartEventIfAllowed(gEventManager, 0x192, position.x >= 0.0f ? 0 : 1, 0);
    SetChildInterestFlags(roomActors, 6);
}

s32 HandlePlayerItemTransferReply(ObjectSyosakuState* self, StateEvent* event) {
#ifdef AWL_HOST
    if (static_cast<s32>(event->field00) == Player(self).id) {
#else
    if (static_cast<s32>(event->field00) == Field<s32>(Field<void*>(self, 0x14), 4)) {
#endif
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
#ifdef AWL_HOST
    PlayerActor& player = Player(self);
    MotionSequence* playback = &player.display->playback;
    if (IsCurrentMotionFinished(playback) || !RequiresMotionCompletion(playback)) {
        if (IsCurrentMotionFinished(playback) ||
            UpdatePlayerMovement(&player, NULL, NULL, NULL, NULL) != lbl_8034A250) {
#else
    if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54) || !RequiresMotionCompletion(Field<s32>(self, 0xBC) + 0x54)) {
        if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54) ||
            UpdatePlayerMovement(self, NULL, NULL, 0, 0) != lbl_8034A250) {
#endif
            ChangePlayerState(self, 1);
            return;
        }
        CheckPlayerMovementTransitions(self);
    }
}
}
