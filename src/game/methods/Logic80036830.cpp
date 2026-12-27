#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/states/ObjectSyosakuState.h"
#include "game/Virtual.h"

extern "C" {
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void SetChildInterestFlags(void*, u32);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
void UpdateCommandSlotIcon(void*, s32, s32);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
extern const f32 lbl_8034A300;
extern void* gRuntimeState;
extern void* gDialogTask;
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
    SetActorDisplayExpression(Field<s32>(self, 0xBC), 0x1E);
}

void BeginPlayerMilkCollection(ObjectSyosakuState* self) {
    StartAction(self, 0x2F);
    Field<s32>(self, 0x1368) = 0;
}

void BeginLivestockGuideContact(ObjectSyosakuState* self) {
    StartAction(self, 0x28, Field<s32>(self, 0x138C), 1.0f);
    Field<s32>(self, 0x1368) = 0;
    Field<s32>(self, 0x14B0) = 0;
    Field<s32>(self, 0x128) = 0x67;
    UpdateCommandSlotIcon(self->data + 0xDC, 0, 0x67);
    SetChildInterestFlags(roomActors, 2);
}

void BeginPlayerItemToss(ObjectSyosakuState* self) {
    StartAction(self, 0x21);
    Field<s32>(self, 0x1368) = 0;
}

s32 ResumeClockAndIdlePlayerOnReply(ObjectSyosakuState* self, StateEvent* event) {
    s32 sender = event->field00;
    if (sender == Field<s32>(Field<void*>(self, 0x14), 4)) {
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
    if (sender == Field<s32>(Field<void*>(self, 0x14), 4)) {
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
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerOpenPassage(ObjectSyosakuState* self) {
    StartAction(self, 0);
}

void BeginPlayerDoorKnock(ObjectSyosakuState* self) {
    StartAction(self, 9);
    SetAnimationEventTrack(self->data + 0xC4, GetAnimationEventTrack(6));
}

void BeginBlockedPassageCheck(ObjectSyosakuState* self) {
    gClock->running = false;
    StartAction(self, 0xA);
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerPassageWalk(ObjectSyosakuState* self) {
    Field<f32>(self, 0x1370) = 0.04f;
    StartAction(self, 2, 0x35, 30.0f * Field<f32>(self, 0x1370) / 1.5f);
    Field<s32>(self, 0x1368) = 0;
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
    Field<SyosakuStatus*>(self, 0x135C)->secondary = Field<s32>(self, 0x1388);
    SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
    StartAction(self, 0x3B);
    Field<s32>(self, 0x1368) = 0;
    SetPlayerActionMaskForCarriedActor(self, Field<SyosakuStatus*>(self, 0x135C)->Secondary(), 0);
}

void EnterHeldChildIdle(ObjectSyosakuState* self) {
    StartAction(self, 0x3D);
    Field<u8>(self, 0x1350) = 1;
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
    Field<s32>(self, 0x1368) = 0;
}

s32 PlaySoundEffect(void*, s32, s32);
void ClearMotionChildAttachment(s32);
extern u8* gSaveGame;
extern void* gSoundManager;

void ReleasePlayerCropShipment(ObjectSyosakuState* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 10) {
        ClearMotionChildAttachment(Field<s32>(self, 0xBC) + 0x54);
        Field<Method3<4, 0x1C, void, s32, s32, s32> >(gSaveGame, 0x111BC)
            .Invoke(Field<s32>(Field<void*>(self, 0x135C), 0x144), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0;
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}

void ReleasePlayerProductShipment(ObjectSyosakuState* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 10) {
        ClearMotionChildAttachment(Field<s32>(self, 0xBC) + 0x54);
        Field<Method3<4, 0x1C, void, s32, s32, s32> >(gSaveGame, 0x1119C)
            .Invoke(Field<s32>(Field<void*>(self, 0x135C), 0x144), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0;
        PlaySoundEffect(gSoundManager, 0x107, 0);
        AdvancePlayerState(self);
    }
}
}
