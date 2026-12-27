#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/MapObject.h"
#include "game/Motion.h"
#include "game/PlayerStatus.h"

#ifdef AWL_HOST
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
typedef PlayerActor PlayerActionState;
typedef SlotDisplay::Screen CommandSlots;
typedef ResidentSlot ActorDisplay;
#else
struct ActorDisplay;
#endif
struct ActorModel;
struct DialogTask;
struct EventManager;
struct FishingManager;
struct GplInstance;
struct ReportRecord;
struct RuntimeState;
struct SaveGame;
struct ScreenEffectTask;
struct SoundManager;
struct WaypointPath;

#ifndef AWL_HOST
struct ActionState {
    s32 action;
};

struct CommandSlots : Task {
    s32 BeginUpdate(u32 events);
    s32 slots[4];
};

struct PlayerActionState : PositionedActor, Task {
    ActorDisplay* display;
    ActionState animation;
    u8 dataC4[0xDC - 0xC4];
    CommandSlots overlay;
    u8 data138[0x135C - 0x138];
    PlayerStatus* status;
    u8 data1360[0x1368 - 0x1360];
    s32 timer;
    u8 data136C[0x138C - 0x136C];
    TargetId targetId;
    u8 data1394[0x1454 - 0x1394];
    GplInstance* primary;
    u8 data1458[0x14CC - 0x1458];
    LinkedMapObject linked;
};

#endif

extern "C" {
s32 SetActorPosition(ItemGroup59&, const Vec*);
const MotionStep* SelectPlayerActionMotion(ActionState*, s32 action, s32 actor, s32 item, s32 target,
                                         s32 mode, u8 alternate);
void RefreshPlayerHeldItemModel(PlayerActionState*);
s32 ChangePlayerState(PlayerActionState*, s32);
s32 AdvancePlayerState(PlayerActionState*);
void SetDefaultPlayerActionMask(PlayerActionState*, u8);
void SetPlayerActionMaskForCarriedActor(PlayerActionState*, s32, s32);
void DispatchPlayerInteractionCommands(PlayerActionState*);
void PlayPlayerActionMotion(ActorDisplay*, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(ActorDisplay*, const MotionStep*);
void SetActorDisplayExpression(ActorDisplay*, s32);
void SetActorDisplayHeldItem(ActorDisplay*, GplInstance*);
void SetActorDisplayHeldModel(ActorDisplay*, ActorModel*);
void UpdateCommandSlotIcon(CommandSlots*, s32 slot, s32 command);
void SetReportResult(ReportRecord*, s32);
s32 PlaySoundEffect(SoundManager*, s32, s32);
#ifdef AWL_HOST
bool TryStartEventIfAllowed(EventManager*, s32, s32, s32);
void ResetWaypointPath(Cast::Path*);
#else
s32 TryStartEventIfAllowed(EventManager*, s32, s32, s32);
void ResetWaypointPath(WaypointPath*);
#endif
void MoveMapObject(MapObjectBase*, Vec*, const Vec*, const Vec*);
void EnableFishingManager(FishingManager*);
void DisableFishingManager(FishingManager*);
s32 TryStartFishingCast(FishingManager*);
void StartScreenEffect(ScreenEffectTask*, s32);
extern FishingManager* gFishingManager;
#ifndef AWL_HOST
extern RuntimeState* gRuntimeState;
#endif
extern ScreenEffectTask* gScreenEffectsAlias;
extern EventManager* gEventManager;
#ifdef AWL_HOST
bool IsDialogueWindowActive();
#else
extern DialogTask* gDialogTask;
#endif
#ifndef AWL_HOST
extern SaveGame* gSaveGame;
#endif
extern SoundManager* gSoundManager;
extern GameClock* gClockAlias;

void RestorePlayerHeldDisplay(PlayerActionState* self) {
    if (self->status->item && self->primary) {
        SetActorDisplayHeldItem(self->display, self->primary);
        return;
    }
    if (self->status->carried) {
#ifdef AWL_HOST
        ActorModel* model = gRuntimeState->carriedModel;
#else
        ActorModel* model = Field<ActorModel*>(gRuntimeState, 0x3EC);
#endif
        if (model) {
            SetActorDisplayHeldModel(self->display, model);
        }
    }
}

void UpdatePlayerDisplayExpression(PlayerActionState* self) {
    SetActorDisplayExpression(self->display, GetPlayerExpression(self->status));
}

void DispatchIdlePlayerCommands(PlayerActionState* self) {
    DispatchPlayerInteractionCommands(self);
}

void EnterPlayerMovement(PlayerActionState* self) {
    SetPlayerActionMaskForCarriedActor(self, self->status->carried, 0);
}

void PlayPlayerLandingMotion(PlayerActionState* self) {
    PlayPlayerActionMotion(self->display, 6, 0x35, 0, 0, 4);
}

void PlayPlayerMountSound(PlayerActionState* self) {
    if (++self->timer == 2) {
        PlaySoundEffect(gSoundManager, 0xF2, 0);
    }
}

void EnterPlayerRiding(PlayerActionState* self) {
    self->linked.enabled = 0;
    PlayPlayerActionMotion(self->display, 0x4E, 0x35, 0, 0, 4);
}

void BeginPlayerDismountRight(PlayerActionState* self) {
    PlayPlayerActionMotion(self->display, 0x4C, 0x35, 0, 0, 4);
    self->timer = 0;
    SetDefaultPlayerActionMask(self, 0);
}

void BeginPreferredPlayerDismount(PlayerActionState* self) {
    PlayPlayerActionMotion(self->display, 0x4D, 0x35, 0, 0, 4);
    self->timer = 0;
    SetDefaultPlayerActionMask(self, 0);
}

void UpdatePlayerDismountSound(PlayerActionState* self) {
    if (++self->timer == 3) {
        PlaySoundEffect(gSoundManager, 0xF2, 0);
    }
}

void BeginBlockedDoorCheck(PlayerActionState* self) {
    gClockAlias->running = false;
    PlayPlayerActionMotion(self->display, 0xA, self->targetId.kind, 0, self->status->carried, 4);
    self->timer = 0;
}

void BeginBlockedExitPath(PlayerActionState* self) {
    gClockAlias->running = false;
#ifdef AWL_HOST
    ResetWaypointPath(&self->path);
#else
    ResetWaypointPath(&Field<WaypointPath>(self, 0x139C));
#endif
}

void FinishPlayerPassageWalk(PlayerActionState* self) {
    if (self->timer >= 30) {
        AdvancePlayerState(self);
    }
}

static inline void PlayItemMotion(PlayerActionState* self, s32 action, s32 actor, s32 item) {
    const MotionStep* motion = SelectPlayerActionMotion(&self->animation, action, actor, item, 0, 4, 0);
    PlayActorMotionSequence(self->display, motion);
}

void BeginEatingWelcomush(PlayerActionState* self) {
    PlayItemMotion(self, 0x1F, self->targetId.kind, self->status->item);
}

void StartWelcomushEffect(PlayerActionState* self) {
    StartScreenEffect(gScreenEffectsAlias, 2);
    self->timer = 0;
}

void FinishWelcomushEffectDelay(PlayerActionState* self) {
    if (self->timer >= 30) {
        AdvancePlayerState(self);
    }
}

s32 TryStartKitchenDoor34Event() {
    return TryStartEventIfAllowed(gEventManager, 0x152, 0, 0);
}

void AwaitKitchenDoor34Event(PlayerActionState* self) {
    ChangePlayerState(self, 0xF);
}

s32 TryStartPlayerBathEvent() {
    return TryStartEventIfAllowed(gEventManager, 0x151, 0, 0);
}

void AwaitPlayerBathEvent(PlayerActionState* self) {
    ChangePlayerState(self, 0xF);
}

static inline void ShowHeldItem(PlayerActionState* self, s32 item) {
    self->status->item = item;
    RefreshPlayerHeldItemModel(self);
    SetActorDisplayHeldItem(self->display, self->primary);
}

void EquipPlayerDigTool(PlayerActionState* self) {
    ShowHeldItem(self, 0x4FF);
}

void FinishEquippingDigTool(PlayerActionState* self) {
    ChangePlayerState(self, 0);
}

void PlayPlayerDigMotion(PlayerActionState* self) {
    PlayItemMotion(self, 0x5D, self->targetId.kind, self->status->item);
}

static inline void UpdateDigPosition(PlayerActionState* self) {
    Vec position;
    const Vec* current = &self->position;
    MoveMapObject(&self->linked, &position, current, current);
    SetActorPosition(*self, &position);
}

void UpdatePlayerDigPosition(PlayerActionState* self) {
    UpdateDigPosition(self);
}

void ShowPlayerDigFind(PlayerActionState* self) {
#ifdef AWL_HOST
    s32 item = gSaveGame->report.value;
#else
    s32 item = Field<s32>(gSaveGame, 0x14D28);
#endif
    ShowHeldItem(self, item);
    PlayItemMotion(self, 0x5E, self->targetId.kind, item);
}

void UpdateDigRevealPosition(PlayerActionState* self) {
    UpdateDigPosition(self);
}

void FinishDigFindDialogue(PlayerActionState* self) {
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) == 0) {
#endif
        gClockAlias->running = true;
        ChangePlayerState(self, 0xDE);
    }
}

void PlayDigFindStorageMotion(PlayerActionState* self) {
#ifdef AWL_HOST
    PlayItemMotion(self, 0x5F, self->targetId.kind, gSaveGame->report.value);
#else
    PlayItemMotion(self, 0x5F, self->targetId.kind, Field<s32>(gSaveGame, 0x14D28));
#endif
}

void UpdateDigStoragePosition(PlayerActionState* self) {
    UpdateDigPosition(self);
}

void UpdateEmptyDigPosition(PlayerActionState* self) {
    UpdateDigPosition(self);
}

void FinishEmptyDig(PlayerActionState* self) {
    ChangePlayerState(self, 0);
}

void CheckDigsiteReportRoom(PlayerActionState* self) {
#ifdef AWL_HOST
    if (gSaveGame->rooms[6] == 0x28) {
#else
    if (Field<s32>(gSaveGame, 0x2A2A8) == 0x28) {
#endif
        ChangePlayerState(self, 0);
        return;
    }
#ifdef AWL_HOST
    SetReportResult(&gSaveGame->report, 3);
#else
    SetReportResult(&Field<ReportRecord>(gSaveGame, 0x14C04), 3);
#endif
    ChangePlayerState(self, 0);
}

static inline void ClearCommand(PlayerActionState* self, s32 slot) {
    self->overlay.slots[slot] = 0;
    UpdateCommandSlotIcon(&self->overlay, slot, 0);
}

void PreparePlayerFishingCast(PlayerActionState* self) {
    EnableFishingManager(gFishingManager);
    ClearCommand(self, 1);
    ClearCommand(self, 3);
    ClearCommand(self, 2);
}

void AdvanceToPlayerFishingCast(PlayerActionState* self) {
    ChangePlayerState(self, 0xE3);
}

void StartPlayerFishingCast(PlayerActionState* self) {
    TryStartFishingCast(gFishingManager);
    PlayItemMotion(self, 0x60, 0x35, self->status->item);
}

void FinishRejectedFishingCast(PlayerActionState* self) {
    DisableFishingManager(gFishingManager);
    ChangePlayerState(self, 0);
}
}
