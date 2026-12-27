#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/PlayerStatus.h"
#include "game/State.h"
#include "game/VectorMath.h"

struct MessageState;
#ifdef AWL_HOST
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
typedef PlayerActor PlayerActionState;
typedef ResidentSlot ActorDisplay;
#else
struct AnimalModel;
struct ActorPose {
    u8 data[0x3BC];
    AnimalModel* model;
    Vec position, heading;
};

struct ActorDisplay;

struct PlayerActionState {
    u8 data[0xBC];
    ActorDisplay* display;
    u8 animation[0x135C - 0xC0];
    PlayerStatus* status;
};
#endif

extern "C" {
void AddGameTimeSeconds(GameTime*, u32);
s32 SetActorPosition(ItemGroup59&, const Vec*);
#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void PlayActorMotionSequence(ActorDisplay*, const MotionStep*);
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(ActorDisplay*, s32);
#endif
void StopPlayerMovement(PlayerActionState*, u8);
s32 AdvancePlayerState(PlayerActionState*);
void RestorePlayerHeldDisplay(PlayerActionState*);
void UpdatePlayerDisplayExpression(PlayerActionState*);
void EnterPlayerMovement(PlayerActionState*);
void UpdatePlayerLocomotion(PlayerActionState*, StateEvent*);
void DispatchFishingSessionCommands(PlayerActionState*, StateEvent*);
void SetActorDisplayExpression(ActorDisplay*, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(MessageState*, s32, s32, s32, s32, s32, s32, s32);
#endif
extern s32 lbl_80346A8C;
extern s32 lbl_80346AB8;
extern s32 lbl_80346ABC;
extern s32 lbl_80346AC0;
extern s32 lbl_80346AC4;
extern s32 lbl_80346AC8;
extern s32 lbl_80346ACC;
extern s32 lbl_80346AD0;
extern s32 lbl_80346AD4;
extern s32 lbl_80346AD8;
extern s32 lbl_80346ADC;
extern s32 lbl_80346AE4;
extern s32 lbl_80346AE8;
extern s32 lbl_80346AEC;
extern s32 lbl_80346AF0;
extern s32 lbl_80346AF4;
extern s32 lbl_80346AF8;
extern s32 lbl_80346B00;
extern s32 lbl_80346B04;
extern s32 lbl_80346B10;
extern s32 lbl_80346B14;
extern s32 lbl_80346B20;
extern s32 lbl_80346B24;
extern s32 lbl_80346B28;
extern s32 lbl_80346B2C;
extern s32 lbl_80346B30;
extern s32 lbl_80346B34;
extern s32 lbl_80346B38;
extern s32 lbl_80346B3C;
extern s32 lbl_80346B40;
extern s32 lbl_80346BA8;
extern s32 lbl_80346BAC;
extern MessageState* gDialogTask;
#ifndef AWL_HOST
extern ActorPose* gRuntimeState;
extern void* gSaveGame;
#endif
extern GameClock* gClockAlias;
extern s32 lbl_8034A360;
extern s32 lbl_8034A364;
extern s32 lbl_8034A368;

void SyncRiderWithHorse(LinkedActor* rider, StateEvent*) {
#ifdef AWL_HOST
    SetActorPosition(*rider, &gRuntimeState->start);
    CopyVector(&rider->direction, &gRuntimeState->end);
#else
    ActorPose* horse = gRuntimeState;
    SetActorPosition(*rider, &horse->position);
    CopyVector(&rider->direction, &horse->heading);
#endif
}

void AwaitBlockedExitReply(PlayerActionState* self, StateEvent*) {
    AdvancePlayerState(self);
}

s32 OpenDigFindDialogue() {
    gClockAlias->running = false;
#ifdef AWL_HOST
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, gSaveGame->report.first, -1, 0x70, 0, 0);
#else
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, Field<s16>(gSaveGame, 0x14D2C), -1, 0x70, 0, 0);
#endif
}

static inline void PlayFishingMotion(PlayerActionState* self, s32 action) {
#ifdef AWL_HOST
    const MotionStep* motion = SelectPlayerActionMotion(&self->animation, action, 0x35, self->status->item, 0, 4, 0);
#else
    s32 motion = SelectPlayerActionMotion(self->animation, action, 0x35, self->status->item, 0, 4, 0);
#endif
    PlayActorMotionSequence(self->display, motion);
}

void PlayFishingWaitMotion(PlayerActionState* self) {
    PlayFishingMotion(self, 0x61);
}

void PlayMissedFishReelMotion(PlayerActionState* self) {
    PlayFishingMotion(self, 0x62);
}

void PlayHookedFishReelMotion(PlayerActionState* self) {
    PlayFishingMotion(self, 0x63);
}

void PlayFishingCatchMotion(PlayerActionState* self) {
    PlayFishingMotion(self, 0x62);
}

void PlayFishingSessionTransitionPose(PlayerActionState* self) {
    PlayFishingMotion(self, 0);
}

void RestoreFishingSessionHeldModel(PlayerActionState* self) {
    RestorePlayerHeldDisplay(self);
}

void RefreshFishingSessionExpression(PlayerActionState* self, StateEvent*) {
    UpdatePlayerDisplayExpression(self);
}

void ForwardFishingSessionCommands(PlayerActionState* self, StateEvent* event) {
    DispatchFishingSessionCommands(self, event);
}

void SetFishingSessionActionMask(PlayerActionState* self) {
    EnterPlayerMovement(self);
}

void UpdateFishingSessionMovement(PlayerActionState* self, StateEvent* event) {
    UpdatePlayerLocomotion(self, event);
}

void UpdatePlayerCarryExpression(PlayerActionState* self, StateEvent*) {
    SetActorDisplayExpression(self->display, GetPlayerExpression(self->status));
}

void StopPlayerUntilResumeEvent(PlayerActionState* self) {
    StopPlayerMovement(self, 1);
}

void StopPlayerBeforeRoomExit(PlayerActionState* self) {
    StopPlayerMovement(self, 1);
}

PlayerStatus* ResetPlayerStatusGauges(PlayerStatus* self) {
    self->stamina.Set(lbl_8034A360);
    self->mood.Set(lbl_8034A364);
    self->fullness.Set(lbl_8034A368);
    return self;
}

s32 SchedulePlayerShortRest(PlayerStatus* self) {
    CopyCurrentGameTime(&self->wakeTime);
    AddGameTimeSeconds(&self->wakeTime, 10800);
    s32 frames = CalculateDreamFrames(self, 10800);
    self->dreamFrames = frames;
    self->dreamType = 0;
    return frames;
}

PlayerStatus* ApplyHungerMoodPenalty(PlayerStatus* self) {
    self->mood.Subtract(lbl_80346A8C);
    return self;
}

s32 ScheduleNormalPlayerSleep(PlayerStatus* self) {
    CopyCurrentGameTime(&self->sleepTime);
    u32 seconds = CalculatePlayerSleepSeconds(self);
    CopyCurrentGameTime(&self->wakeTime);
    AddGameTimeSeconds(&self->wakeTime, seconds);
    self->dreamFrames = CalculateDreamFrames(self, seconds);
    s32 dream = GetPlayerDreamType(self);
    self->dreamType = dream;
    return dream;
}

void ApplyNormalPlayerSleep(PlayerStatus* self) {
    u32 seconds = CalculatePlayerSleepSeconds(self);
    u32 recovery = self->recoveryRate * seconds / 100;
    self->stamina.Add(recovery * 200 / 100);
    if (self->mood.value >= lbl_80346AB8 && self->mood.value < lbl_80346ABC) {
        self->mood.Add(lbl_80346AC0);
        if (self->mood.value > lbl_80346AC4) {
            self->mood.Set(lbl_80346AC8);
        }
    } else if (self->mood.value > lbl_80346ACC && self->mood.value < lbl_80346AD0) {
        self->mood.Subtract(lbl_80346AD4);
        if (self->mood.value < lbl_80346AD8) {
            self->mood.Set(lbl_80346ADC);
        }
    }
    self->fullness.Subtract(seconds * 100 / 100);
    self->awakeLimit = self->wakeTime;
    AddGameTimeSeconds(&self->awakeLimit, 216000);
    self->sleepinessTime = self->wakeTime;
    AddGameTimeSeconds(&self->sleepinessTime, 57600);
}

PlayerStatus* AcknowledgePlayerSleepinessWarning(PlayerStatus* self) {
    if (self->sleepinessWarning == 1) {
        self->sleepy = 1;
    }
    self->sleepinessWarning = 2;
    return self;
}

s32 CheckPlayerStaminaWarning20(PlayerStatus* self) {
    s32 warn = 0;
    if (!self->staminaWarning20) {
        if (self->stamina.value * lbl_80346AE4 / 100000 <= 20) {
            warn = 1;
            self->staminaWarning20 = 1;
        }
    } else if (self->stamina.value * lbl_80346AE8 / 100000 >= 25) {
        self->staminaWarning20 = 0;
    }
    return warn;
}

s32 CheckPlayerStaminaWarning40(PlayerStatus* self) {
    s32 warn = 0;
    if (!self->staminaWarning40) {
        if (self->stamina.value * lbl_80346AEC / 100000 <= 40) {
            warn = 1;
            self->staminaWarning40 = 1;
        }
    } else if (self->stamina.value * lbl_80346AF0 / 100000 >= 45) {
        self->staminaWarning40 = 0;
    }
    return warn;
}

s32 IsPlayerStaminaBelow30(PlayerStatus* self) {
    return self->stamina.value * lbl_80346AF4 / 100000 < 30;
}

u8 CheckPlayerHungerWarning(PlayerStatus* self) {
    if (self->fullness.value * lbl_80346AF8 / 1350000 <= 20) {
        return self->hungerWarning == 0;
    }
    self->hungerWarning = 0;
    return 0;
}

s32 GetFullnessLossStaminaFactor(PlayerStatus* self) {
    s32 stamina = self->stamina.value;
    if (stamina <= lbl_80346B00) {
        return -(lbl_80346B04 * stamina) / 100000 + 500;
    }
    return 100;
}

s32 GetStaminaCostFullnessFactor(PlayerStatus* self) {
    s32 fullness = self->fullness.value;
    if (fullness <= lbl_80346B10) {
        return (lbl_80346B14 - fullness) * 200 / 1350000 + 100;
    }
    return 100;
}

s32 GetStaminaRecoveryFullnessFactor(PlayerStatus* self) {
    return self->fullness.value * lbl_80346B20 / 1350000 + 20;
}

s32 GetStaminaCostMoodFactor(PlayerStatus* self) {
    s32 mood = self->mood.value;
    if (mood * lbl_80346B24 < 2499975) {
        return mood * lbl_80346B28 * 100 / 2499975 + 100;
    }
    if (mood * lbl_80346B2C <= 7499925) {
        return (lbl_80346B30 * mood * 50 + 9999900) / 49999;
    }
    return (mood * lbl_80346B34 - 2499975) / 24999;
}

s32 GetStaminaRecoveryMoodFactor(PlayerStatus* self) {
    s32 mood = self->mood.value;
    if (mood * lbl_80346B38 < 2499975) {
        return (-mood * 50 + 2499975) / 24999;
    }
    if (mood * lbl_80346B3C < 7499925) {
        return lbl_80346B40 * mood * 50 / 49999;
    }
    return (-mood * 50 + 7499925) / 24999;
}

void SetPlayerActionSkillGroup(PlayerStatus* self, s32 action, s32 item) {
    ClassifyPlayerActionSkill(self, &self->skillGroup, NULL, NULL, action, item, 0x35, 1);
}

s32 GetStaminaEffectPercent(PlayerStatus* self) {
    return self->stamina.value * lbl_80346BA8 / 100000;
}

s32 GetStaminaWarningIconPercent(PlayerStatus* self) {
    return self->stamina.value * lbl_80346BAC / 100000;
}
}
