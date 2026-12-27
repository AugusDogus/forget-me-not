#include "game/PlayerFields.h"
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

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ScreenEffect.h"
struct FishingManager;
struct SceneController;
struct ScreenFade;
typedef ResidentSlot PlayerActorDisplay;
typedef PlayerActor PlayerAction;
extern "C" u8 IsCurrentMotionFinished(const void*);
#define PLAYER_ACTION(self) Player(self)
#define PLAYER_ACTION_DONE(player) IsCurrentMotionFinished(&(player).display->playback)
#else
#define PLAYER_ACTION(self) Field<PlayerAction>(self, 0xBC)
#define PLAYER_ACTION_DONE(player) (player).MotionFinished()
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
#endif

extern "C" {
#ifdef AWL_HOST
u8 IsAlarmEnabled(const CalendarState*);
#else
u8 IsAlarmEnabled(const void*);
#endif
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
#ifndef AWL_HOST
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
#endif
bool IsScreenFading(const ScreenFade*);
extern FishingManager* gFishingManager;
extern ScreenFade* gScreenEffectsAlias;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern GameClock* gClockAlias;
extern SceneController* gSceneController;
#ifdef AWL_HOST
extern const GXColor quickFadeStart, quickFadeToBlack;
extern const GXColor placementFadeStart, placementFadeToBlack;
extern const GXColor eventFadeStart, eventFadeBlack;
extern const GXColor longFadeStart, longFadeBlack;
#else
extern u32 lbl_8034A2DC;
extern u32 lbl_8034A324;
extern u32 lbl_8034A334;
extern u32 lbl_8034A358;
extern u32 lbl_8034CC88;
extern u32 lbl_8034CC94;
extern u32 lbl_8034CC9C;
extern u32 lbl_8034CCA8;
#endif

void BeginPlayerJumpWindup(ObjectSyosakuState* self) {
    PlayerAction& player = PLAYER_ACTION(self);
    PlayPlayerActionMotionAtSpeed(player.display, 4, 0x35, 0, 0, 4, 2.0f);
    SetPlayerActionMaskForCarriedActor(self, player.status->carried, 8);
}

void FinishPlayerJumpWindup(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        ChangePlayerState(self, PlayerJumping);
    }
}

void FinishPlayerJump(ObjectSyosakuState* self) {
#ifdef AWL_HOST
    PlayerActor& jump = Player(self);
    if (jump.enabled) {
#else
    PlayerJump& jump = Field<PlayerJump>(self, 0x1460);
    if (jump.landed) {
#endif
        PlayRumblePattern(0);
        jump.object.Detach();
        ChangePlayerState(self, PlayerIdle);
    }
}

void FinishPlayerLanding(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        ChangePlayerState(self, PlayerMovement);
    }
}

void FinishPlayerDoorKnock(ObjectSyosakuState* self) {
    PlayerAction& player = PLAYER_ACTION(self);
    if (PLAYER_ACTION_DONE(player)) {
#ifdef AWL_HOST
        SetAnimationEventTrack(&player.motion, NULL);
#else
        SetAnimationEventTrack(&player.animation, NULL);
#endif
        AdvancePlayerState(self);
    }
}

void FinishStowingItemAtDoor(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        AdvancePlayerState(self);
    }
}

void FinishWelcomushPickup(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        AdvancePlayerState(self);
    }
}

void FinishEatingWelcomush(ObjectSyosakuState* self) {
    PlayerAction& player = PLAYER_ACTION(self);
    if (PLAYER_ACTION_DONE(player)) {
        player.status->item = NoItem;
        AdvancePlayerState(self);
    }
}

void AdvanceDigFindToDialogue(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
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
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        DisableFishingManager(gFishingManager);
        ChangePlayerState(self, PlayerIdle);
    }
}

void AdvanceFishingCatchToFade(ObjectSyosakuState* self) {
    if (PLAYER_ACTION_DONE(PLAYER_ACTION(self))) {
        ChangePlayerState(self, FishingCatchFade);
    }
}

void BeginFishingCatchFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(quickFadeStart, quickFadeToBlack, 0.2f, true, false);
#else
    u32 from;
    u32 to = lbl_8034A324;
    from = lbl_8034CC94;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.2f, true, false);
#endif
}

#ifdef AWL_HOST
static inline bool AlarmAvailable() {
    return gSaveGame->flag299AB && IsAlarmEnabled(&gSaveGame->calendar);
}
#else
enum { AlarmOffset = 0x27DDC };

static inline bool AlarmAvailable() {
    return gSaveGame[0x299AB] != 0;
}
#endif

void SchedulePlayerSleep(PlayerStatus* self) {
#ifdef AWL_HOST
    if (AlarmAvailable()) {
#else
    if (AlarmAvailable() && IsAlarmEnabled(gSaveGame + AlarmOffset)) {
#endif
        ScheduleTimedPlayerSleep(self);
    } else {
        ScheduleNormalPlayerSleep(self);
    }
}

void StartFishingReturnFadeOut(ObjectSyosakuState* self) {
    gClockAlias->running = false;
    PlayerAction& player = PLAYER_ACTION(self);
#ifdef AWL_HOST
    PlayActorMotionSequence(player.display,
                            SelectPlayerActionMotion(&player.animation, 0, 0x35, player.status->item, 0, 4, 0));
    gScreenEffects->fade.Start(placementFadeStart, placementFadeToBlack, 1.0f, true, false);
#else
    PlayActorMotionSequence(player.display,
                            SelectPlayerActionMotion(&player.motion, 0, 0x35, player.status->item, 0, 4, 0));
    u32 from;
    u32 to = lbl_8034A334;
    from = lbl_8034CC9C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
#endif
}

void StartPlayerRoomExitFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(eventFadeStart, eventFadeBlack, 1.0f, true, false);
#else
    u32 from;
    u32 to = lbl_8034A358;
    from = lbl_8034CCA8;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
#endif
}

void BeginWelcomushFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(longFadeStart, longFadeBlack, 2.0f, true, false);
#else
    u32 from;
    u32 to = lbl_8034A2DC;
    from = lbl_8034CC88;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 2.0f, true, false);
#endif
}

void ApplyPlayerSleep(PlayerStatus* self) {
#ifdef AWL_HOST
    if (AlarmAvailable()) {
#else
    if (AlarmAvailable() && IsAlarmEnabled(gSaveGame + AlarmOffset)) {
#endif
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

#ifndef AWL_HOST
struct BoxOwner : VirtualPrefix<4> {
    virtual ~BoxOwner();
    ObjectBoxStorage* box;
};
#endif

extern "C" {
bool ChangeOwnedBoxItem(BoxOwner* self, s32 item, s32 amount, s32 slot) {
    return self->box->Change(item, amount, slot);
}

bool CanChangeOwnedBoxItem(const BoxOwner* self, s32 item, s32 amount) {
    return self->box->CanChange(item, amount);
}
}
