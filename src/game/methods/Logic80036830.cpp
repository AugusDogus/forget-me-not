#include "game/PlayerFields.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/states/ObjectSyosakuState.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

extern "C" {
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void SetChildInterestFlags(void*, u32);
#ifdef AWL_HOST
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(ResidentSlot*, s32);
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
#else
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
#endif
void UpdateCommandSlotIcon(void*, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
#ifdef AWL_HOST
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
#else
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
#endif
extern const f32 lbl_8034A300;
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern void* gDialogTask;
}

namespace {
#ifdef AWL_HOST
inline void StartAction(ObjectSyosakuState* self, s32 action) {
    PlayerActor& player = Player(self);
    PlayPlayerActionMotion(player.display, action, player.targetId.kind, player.status->item,
                           player.status->carried, 4);
}

inline void StartAction(ObjectSyosakuState* self, s32 action, s32 kind, f32 rate) {
    PlayerActor& player = Player(self);
    PlayPlayerActionMotionAtSpeed(player.display, action, kind, player.status->item,
                                  player.status->carried, 4, rate);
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

inline void StartAction(ObjectSyosakuState* self, s32 action) {
    PlayPlayerActionMotion(Field<s32>(self, 0xBC), action, Field<s32>(self, 0x138C),
                Field<SyosakuStatus*>(self, 0x135C)->Primary(),
                Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 4);
}

inline void StartAction(ObjectSyosakuState* self, s32 action, s32 kind, f32 rate) {
    PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), action, kind,
                Field<SyosakuStatus*>(self, 0x135C)->Primary(),
                Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 4, rate);
}
#endif

inline void ResumeClock(ObjectSyosakuState* self, s32 sender) {
    // The original checks both bounds, so this action cannot run.
    if (sender < 0x52 && sender > 0xD2) {
        StartAction(self, 0xD);
    }
    gClock->running = true;
}
} // namespace

extern "C" {
void BeginPlayerForcedDrop(ObjectSyosakuState* self) {
    StopPlayerMovement(self, 1);
    StartAction(self, 0);
    SetActorDisplayExpression(PLAYER_FIELD(self, display, s32, 0xBC), 0x1E);
}

void BeginPlayerMilkCollection(ObjectSyosakuState* self) {
    StartAction(self, 0x2F);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginLivestockGuideContact(ObjectSyosakuState* self) {
    StartAction(self, 0x28, PLAYER_FIELD(self, targetId.kind, s32, 0x138C), 1.0f);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    PLAYER_FIELD(self, guidePrevious, s32, 0x14B0) = 0;
    PLAYER_FIELD(self, overlay.slots[0], s32, 0x128) = 0x67;
#ifdef AWL_HOST
    UpdateCommandSlotIcon(&static_cast<PlayerActor*>(self)->overlay, 0, 0x67);
#else
    UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x67);
#endif
    SetChildInterestFlags(roomActors, 2);
}

void BeginPlayerItemToss(ObjectSyosakuState* self) {
    StartAction(self, 0x21);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

s32 ResumeClockAndIdlePlayerOnReply(ObjectSyosakuState* self, StateEvent* event) {
    s32 sender = event->field00;
#ifdef AWL_HOST
    if (sender == Player(self).id) {
#else
    if (sender == Field<s32>(Field<void*>(self, 0x14), 4)) {
#endif
        return 3;
    }
    if (event->kind == 0x1C) {
        ResumeClock(self, sender);
        ChangePlayerState(self, 0);
        return 1;
    }
    return 3;
}

s32 ResumeClockAndAdvancePlayerOnReply(ObjectSyosakuState* self, StateEvent* event) {
    s32 sender = event->field00;
#ifdef AWL_HOST
    if (sender == Player(self).id) {
#else
    if (sender == Field<s32>(Field<void*>(self, 0x14), 4)) {
#endif
        return 3;
    }
    if (event->kind == 0x1C) {
        ResumeClock(self, sender);
        AdvancePlayerState(self);
        return 1;
    }
    return 3;
}

void BeginPlayerDoorOpening(ObjectSyosakuState* self) {
    StartAction(self, 8);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerOpenPassage(ObjectSyosakuState* self) {
    StartAction(self, 0);
}

void BeginPlayerDoorKnock(ObjectSyosakuState* self) {
    StartAction(self, 9);
#ifdef AWL_HOST
    SetAnimationEventTrack(&static_cast<PlayerActor*>(self)->motion, GetAnimationEventTrack(6));
#else
    SetAnimationEventTrack(self->data + 0xC4, GetAnimationEventTrack(6));
#endif
}

void BeginBlockedPassageCheck(ObjectSyosakuState* self) {
    gClock->running = false;
    StartAction(self, 0xA);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerPassageWalk(ObjectSyosakuState* self) {
    PLAYER_FIELD(self, speed, f32, 0x1370) = 0.04f;
    StartAction(self, 2, 0x35, 30.0f * PLAYER_FIELD(self, speed, f32, 0x1370) / 1.5f);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginBlockedExitIdle(ObjectSyosakuState* self) {
    StartAction(self, 0);
}

void OpenWelcomushPrompt(ObjectSyosakuState* self) {
    StartAction(self, 0);
    TryOpenDialogueWindow(gDialogTask, 1, 0x31, 9, -1, 0x70, 0, 0);
    gClock->running = false;
}

void WaitForBarnGateSwing(ObjectSyosakuState* self) {
    StartAction(self, 0, 0x35, lbl_8034A300);
}

void StartChildPickup(ObjectSyosakuState* self) {
#ifdef AWL_HOST
    PlayerActor& player = Player(self);
    player.status->carried = player.target;
    SetActorDisplayHeldModel(player.display, gRuntimeState->carriedModel);
#else
    Field<SyosakuStatus*>(self, 0x135C)->secondary = Field<s32>(self, 0x1388);
    SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
#endif
    StartAction(self, 0x3B);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
#ifdef AWL_HOST
    SetPlayerActionMaskForCarriedActor(self, player.status->carried, 0);
#else
    SetPlayerActionMaskForCarriedActor(self, Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 0);
#endif
}

void EnterHeldChildIdle(ObjectSyosakuState* self) {
    StartAction(self, 0x3D);
    PLAYER_FIELD(self, overlay.showSelection, u8, 0x1350) = 1;
}

void StartHeldChildXMotion(ObjectSyosakuState* self) {
    StartAction(self, 0x3F);
}

void StartHeldChildYMotion(ObjectSyosakuState* self) {
    StartAction(self, 0x41);
}

void StartHeldChildStickUpMotion(ObjectSyosakuState* self) {
    StartAction(self, 0x40);
}

void StartHeldChildTalk(ObjectSyosakuState* self) {
    StartAction(self, 0x3E);
}

void StartChildPutDown(ObjectSyosakuState* self) {
    StartAction(self, 0x3C);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

s32 PlaySoundEffect(void*, s32, s32);
#ifdef AWL_HOST
void ClearMotionChildAttachment(void*);
#else
void ClearMotionChildAttachment(s32);
extern u8* gSaveGame;
#endif
extern void* gSoundManager;

void ReleasePlayerCropShipment(ObjectSyosakuState* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 10) {
#ifdef AWL_HOST
        ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
        gSaveGame->cropStorage.Change(Player(self).status->item, 1, -1);
        Player(self).status->item = NoItem;
#else
        ClearMotionChildAttachment(Field<s32>(self, 0xBC) + 0x54);
        Field<Method3<4, 0x1C, void, s32, s32, s32> >(gSaveGame, 0x111BC)
            .Invoke(Field<s32>(Field<void*>(self, 0x135C), 0x144), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0;
#endif
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}

void ReleasePlayerProductShipment(ObjectSyosakuState* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 10) {
#ifdef AWL_HOST
        ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
        gSaveGame->productStorage.Change(Player(self).status->item, 1, -1);
        Player(self).status->item = NoItem;
#else
        ClearMotionChildAttachment(Field<s32>(self, 0xBC) + 0x54);
        Field<Method3<4, 0x1C, void, s32, s32, s32> >(gSaveGame, 0x1119C)
            .Invoke(Field<s32>(Field<void*>(self, 0x135C), 0x144), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0;
#endif
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}
}
