#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/MapObject.h"
#include "game/Motion.h"
#include "game/PlayerStatus.h"
#include "game/SaveDataManager.h"
#include "game/states/ObjectSyosakuState.h"

enum {
    PlayerIdle = 0,
    PlayerMovement = 1,
    PlayerJumping = 0x18,
    PlayerCondition = 0x1B,
    PlayerShortRest = 0x21,
    PlayerStaminaRest = 0x25,
    DigFindDialogue = 0xDD,
    FishingCatchFade = 0xE9
};

struct PlayerActorDisplay {
    u8 data00[0x54];
    u8 motion[0xD0];
};

struct FishingManager;
struct SceneController;
struct ScreenFade;

struct ActionState {
    s32 action;
};

struct EventTrack;
struct AnimationPlayer {
    EventTrack* track;
    f32 current, previous;
    Vec* position;
    Vec* direction;
    void* model;
};

extern "C" u8 IsCurrentMotionFinished(const void*);

struct PlayerAction {
    PlayerActorDisplay* display;
    ActionState motion;
    AnimationPlayer animation;
    u8 fieldDC[0x135C - 0xDC];
    PlayerStatus* status;

    u8 MotionFinished() const {
        return IsCurrentMotionFinished(display->motion);
    }
};

struct PlayerJump {
    Vec start, velocity, point;
    f32 step;
    u8 landed;
    u8 field1489[0x1504 - 0x1489];
    MapObject object;
};

extern "C" {
u8 IsAlarmEnabled(const void*);
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
s32 ChangePlayerState(ObjectSyosakuState*, s32);
s32 AdvancePlayerState(ObjectSyosakuState*);
s32 TryEnterPlayerConditionState(ObjectSyosakuState*, s32, s32, s32, s32, s32, s32, s32);
void SetPlayerActionMaskForCarriedActor(ObjectSyosakuState*, s32, s32);
void HandlePlayerReelInput(ObjectSyosakuState*);
void FacePlayerTowardFishingPoint(ObjectSyosakuState*);
void PlayPlayerActionMotionAtSpeed(PlayerActorDisplay*, s32, s32, s32, s32, s32, f32);
void PlayActorMotionSequence(PlayerActorDisplay*, const MotionStep*);
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
void DisableFishingManager(FishingManager*);
s32 PlayRumblePattern(s32);
void RequestSceneChange(SceneController*, s32, bool);
// The two packed colors are passed by address.
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern FishingManager* gFishingManager;
extern ScreenFade* gScreenEffectsAlias;
extern u8* gSaveGame;
extern GameClock* gClockAlias;
extern SceneController* gSceneController;
extern u32 lbl_8034A2DC;
extern u32 lbl_8034A324;
extern u32 lbl_8034A334;
extern u32 lbl_8034A358;
extern u32 lbl_8034CC88;
extern u32 lbl_8034CC94;
extern u32 lbl_8034CC9C;
extern u32 lbl_8034CCA8;

void BeginPlayerJumpWindup(ObjectSyosakuState* self) {
    PlayerAction& player = Field<PlayerAction>(self, 0xBC);
    PlayPlayerActionMotionAtSpeed(player.display, 4, 0x35, 0, 0, 4, 2.0f);
    SetPlayerActionMaskForCarriedActor(self, player.status->carried, 8);
}

void FinishPlayerJumpWindup(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        ChangePlayerState(self, PlayerJumping);
    }
}

void FinishPlayerJump(ObjectSyosakuState* self) {
    PlayerJump& jump = Field<PlayerJump>(self, 0x1460);
    if (jump.landed) {
        PlayRumblePattern(0);
        jump.object.Detach();
        ChangePlayerState(self, PlayerIdle);
    }
}

void FinishPlayerLanding(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        ChangePlayerState(self, PlayerMovement);
    }
}

void FinishPlayerDoorKnock(ObjectSyosakuState* self) {
    PlayerAction& player = Field<PlayerAction>(self, 0xBC);
    if (player.MotionFinished()) {
        SetAnimationEventTrack(&player.animation, NULL);
        AdvancePlayerState(self);
    }
}

void FinishStowingItemAtDoor(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        AdvancePlayerState(self);
    }
}

void FinishWelcomushPickup(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        AdvancePlayerState(self);
    }
}

void FinishEatingWelcomush(ObjectSyosakuState* self) {
    PlayerAction& player = Field<PlayerAction>(self, 0xBC);
    if (player.MotionFinished()) {
        player.status->item = NoItem;
        AdvancePlayerState(self);
    }
}

void AdvanceDigFindToDialogue(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        ChangePlayerState(self, DigFindDialogue);
    }
}

void RequestDigsiteMenu() {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        RequestSceneChange(gSceneController, 0x26, false);
    }
}

void UpdatePlayerFishingWait(ObjectSyosakuState* self) {
    FishingManager* fishing = gFishingManager;
    u8 changed = TryEnterPlayerConditionState(self, PlayerShortRest, PlayerCondition, PlayerStaminaRest,
                                               PlayerCondition, PlayerCondition, PlayerCondition, PlayerCondition);
    if (changed) {
        DisableFishingManager(fishing);
    } else {
        FacePlayerTowardFishingPoint(self);
        HandlePlayerReelInput(self);
    }
}

void FinishMissedFishReel(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        DisableFishingManager(gFishingManager);
        ChangePlayerState(self, PlayerIdle);
    }
}

void AdvanceFishingCatchToFade(ObjectSyosakuState* self) {
    if (Field<PlayerAction>(self, 0xBC).MotionFinished()) {
        ChangePlayerState(self, FishingCatchFade);
    }
}

void BeginFishingCatchFade() {
    u32 from;
    u32 to = lbl_8034A324;
    from = lbl_8034CC94;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.2f, true, false);
}

enum { AlarmOffset = 0x27DDC };

static inline bool AlarmAvailable() {
    return gSaveGame[0x299AB] != 0;
}

void SchedulePlayerSleep(PlayerStatus* self) {
    if (AlarmAvailable() && IsAlarmEnabled(gSaveGame + AlarmOffset)) {
        ScheduleTimedPlayerSleep(self);
    } else {
        ScheduleNormalPlayerSleep(self);
    }
}

void StartFishingReturnFadeOut(ObjectSyosakuState* self) {
    gClockAlias->running = false;
    PlayerAction& player = Field<PlayerAction>(self, 0xBC);
    PlayActorMotionSequence(player.display,
                            SelectPlayerActionMotion(&player.motion, 0, 0x35, player.status->item, 0, 4, 0));
    u32 from;
    u32 to = lbl_8034A334;
    from = lbl_8034CC9C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
}

void StartPlayerRoomExitFade() {
    u32 from;
    u32 to = lbl_8034A358;
    from = lbl_8034CCA8;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
}

void BeginWelcomushFade() {
    u32 from;
    u32 to = lbl_8034A2DC;
    from = lbl_8034CC88;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 2.0f, true, false);
}

void ApplyPlayerSleep(PlayerStatus* self) {
    if (AlarmAvailable() && IsAlarmEnabled(gSaveGame + AlarmOffset)) {
        ApplyTimedPlayerSleep(self);
    } else {
        ApplyNormalPlayerSleep(self);
    }
    self->sleepy = 0;
}

void TransferPlayerStatus(PlayerStatus* self, SaveStream* stream) {
    stream->Transfer(&self->stamina.value, sizeof(self->stamina.value));
    stream->Transfer(&self->maxStamina, sizeof(self->maxStamina));
    stream->Transfer(&self->fullness.value, sizeof(self->fullness.value));
    stream->Transfer(&self->mood.value, sizeof(self->mood.value));
    stream->Transfer(&self->ranchingSkill.points, sizeof(self->ranchingSkill.points));
    stream->Transfer(&self->ranchingSkill.level, sizeof(self->ranchingSkill.level));
    stream->Transfer(&self->farmingSkill.points, sizeof(self->farmingSkill.points));
    stream->Transfer(&self->farmingSkill.level, sizeof(self->farmingSkill.level));
    stream->Transfer(&self->cookingSkill.points, sizeof(self->cookingSkill.points));
    stream->Transfer(&self->cookingSkill.level, sizeof(self->cookingSkill.level));
    stream->Transfer(&self->hoePoints, sizeof(self->hoePoints));
    stream->Transfer(&self->sicklePoints, sizeof(self->sicklePoints));
    stream->Transfer(&self->wateringCanPoints, sizeof(self->wateringCanPoints));
    stream->Transfer(&self->cowMilkerPoints, sizeof(self->cowMilkerPoints));
    stream->Transfer(&self->goatMilkerPoints, sizeof(self->goatMilkerPoints));
    stream->Transfer(&self->shearingTool0Points, sizeof(self->shearingTool0Points));
    stream->Transfer(&self->shearingTool1Points, sizeof(self->shearingTool1Points));
    stream->Transfer(&self->shearingTool2Points, sizeof(self->shearingTool2Points));
    stream->Transfer(self->hoeUses, sizeof(self->hoeUses));
    stream->Transfer(self->sickleUses, sizeof(self->sickleUses));
    stream->Transfer(self->wateringCanUses, sizeof(self->wateringCanUses));
    stream->Transfer(&self->cowMilkerUses, sizeof(self->cowMilkerUses));
    stream->Transfer(&self->goatMilkerUses, sizeof(self->goatMilkerUses));
    stream->Transfer(self->shearingToolUses, sizeof(self->shearingToolUses));
    stream->Transfer(&self->brushUses, sizeof(self->brushUses));
    stream->Transfer(self->fishingRodUses, sizeof(self->fishingRodUses));
    stream->TransferInt(reinterpret_cast<s32*>(&self->wakeTime.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&self->sleepTime.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&self->awakeLimit.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&self->sleepinessTime.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&self->nextHungerWarning.ticks));
    stream->Transfer(&self->sleepy, sizeof(self->sleepy));
    stream->Transfer(&self->staminaWarning20, sizeof(self->staminaWarning20));
    stream->Transfer(&self->staminaWarning40, sizeof(self->staminaWarning40));
    stream->Transfer(&self->criticalHungerWarning, sizeof(self->criticalHungerWarning));
    stream->Transfer(&self->hungerWarning, sizeof(self->hungerWarning));
}
}

#include "game/ObjectBoxStorage.h"

struct BoxOwner : VirtualPrefix<4> {
    virtual ~BoxOwner();
    ObjectBoxStorage* box;
};

extern "C" {
bool ChangeOwnedBoxItem(BoxOwner* self, s32 item, s32 amount, s32 slot) {
    return self->box->Change(item, amount, slot);
}

bool CanChangeOwnedBoxItem(const BoxOwner* self, s32 item, s32 amount) {
    return self->box->CanChange(item, amount);
}
}
