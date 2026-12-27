#include "game/PlayerStateEvent.h"
#include "game/FrameEvents.h"
#include "game/Motion.h"
#include "game/PlayerStatus.h"
#include "game/RoomActors.h"
#include "game/State.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
typedef ResidentSlot PlayerActorDisplay;
#else
struct PlayerActorDisplay;
#endif
struct GplInstance;
struct SoundManager;
struct EventManager;

#ifndef AWL_HOST
struct ActionState {
    s32 action;
};

struct TurnController {
    u32 field00;
    Vec target;
    Vec direction;
    f32 step;
};

struct ActionParams {
    s32 action;
    s32 expression;
    s32 direction;
};

#endif

extern "C" void PlayPlayerActionMotion(PlayerActorDisplay*, s32, s32, s32, s32, s32);

#ifndef AWL_HOST
struct PlayerActor : PositionedActor, Task {
    PlayerActorDisplay* display;
    ActionState animation;
    u8 dataC4[0x135C - 0xC4];
    PlayerStatus* status;
    u8 data1360[0x1368 - 0x1360];
    s32 timer;
    u8 data136C[0x1388 - 0x136C];
    s32 target;
    TargetId targetId;
    u8 data1394[0x1434 - 0x1394];
    TurnController turn;
    GplInstance* primary;
    u8 data1458[0x1498 - 0x1458];
    ActionParams condition;

    void PlayItemAction(s32 action);
    void PlayTargetItemAction(s32 action);
};
#endif

inline void PlayerActor::PlayItemAction(s32 action) {
    PlayPlayerActionMotion(display, action, 0x35, status->item, 0, 4);
}

inline void PlayerActor::PlayTargetItemAction(s32 action) {
    PlayPlayerActionMotion(display, action, targetId.kind, status->item, 0, 4);
}

extern "C" {
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void RefreshPlayerHeldItemModel(PlayerActor*);
void StopPlayerMovement(PlayerActor*, s32);
s32 ChangePlayerState(PlayerActor*, s32);
s32 AdvancePlayerState(PlayerActor*);
void PlayPlayerConditionAction(PlayerActor*, const ActionParams*);
void SetChildInfluenceFromTargetKindAndItem(PlayerActor*, s32, s32);
PlayerStatus* ApplyItemFullness(PlayerStatus*, s32);
void SetChildInterestFlags(RoomActors*, u32);
void PlayActorMotionSequence(PlayerActorDisplay*, const MotionStep*);
void SetActorDisplayHeldItem(PlayerActorDisplay*, GplInstance*);
s32 PlaySoundEffect(SoundManager*, s32, s32);
Vec* UpdateTurnDirection(TurnController*);
extern RoomActors* roomActorsAlias;
#ifndef AWL_HOST
extern u8* gRuntimeState;
extern EventManager* gEventManager;
#endif
extern SoundManager* gSoundManager;
extern GameClock* gClockAlias;
extern u32 lbl_8034A1C8;
extern u32 lbl_8034A1CC;

void SetDefaultPlayerActionMask(PlayerActor*, u8 includeExtra) {
    u32 mask = 2;
    if (includeExtra) {
        mask |= lbl_8034A1C8;
    }
    SetChildInterestFlags(roomActorsAlias, mask);
}

void SetPlayerActionMaskForCarriedActor(PlayerActor*, s32 carried, u32 mask) {
    if (carried != 0) {
        if (carried != 2) {
            mask |= lbl_8034A1CC;
        }
    }
    SetChildInterestFlags(roomActorsAlias, mask);
}

void PlayPlayerPickupFollowThrough(PlayerActor* player) {
    player->PlayTargetItemAction(0x23);
}

void BeginPlayerItemHandoff(PlayerActor* player) {
    PlayerStatus* status = player->status;
    AwardPlayerActionSkillPoints(status, 0x23, status->item, player->targetId.kind, 1);
    PlayActorMotionSequence(player->display,
        SelectPlayerActionMotion(&player->animation, 0x1E, player->targetId.kind, player->status->item, 0, 4, 0));
    player->timer = 0;
    SetChildInfluenceFromTargetKindAndItem(player, player->targetId.kind, player->status->item);
    if (player->target == 0x4E) {
#ifdef AWL_HOST
        gRuntimeState->field3F5 = false;
#else
        Field<bool>(gRuntimeState, 0x3F5) = false;
#endif
    }
}

void BeginPlayerTreeShake(PlayerActor* player) {
    SetChildInterestFlags(roomActorsAlias, 0x10);
    PlayPlayerActionMotion(player->display, 0x43, 0x35, 0, 0, 4);
    player->timer = 0;
}

s32 PlayPlayerItemStowMotion(PlayerActor* player) {
    player->PlayItemAction(0x49);
    return PlaySoundEffect(gSoundManager, 0x101, 0);
}

void BeginPlayerItemEquip(PlayerActor* player) {
    RefreshPlayerHeldItemModel(player);
    SetActorDisplayHeldItem(player->display, player->primary);
    player->PlayItemAction(0x48);
}

void BeginPlayerConditionMotion(PlayerActor* player) {
    gClockAlias->running = false;
    StopPlayerMovement(player, 1);
    PlayPlayerConditionAction(player, &player->condition);
}

void UpdatePlayerStaminaRest(PlayerActor* player, StateEvent*) {
    UpdatePlayerRestRecovery(player->status);
}

void ApplyPlayerConsumptionFullness(PlayerActor* player, StateEvent*) {
    PlayerStatus* status = player->status;
    ApplyItemFullness(status, status->item);
}

Vec* UpdatePlayerDialogueTurn(PlayerActor* player, StateEvent*) {
    Vec* direction = UpdateTurnDirection(&player->turn);
    CopyVector(&player->direction, direction);
    return direction;
}

void FinishPlayerDialogueTurn(PlayerActor* player, StateEvent*) {
    if (player->turn.step == 0.0f) {
        AdvancePlayerState(player);
    }
}

void BeginPlayerTalkDelay(PlayerActor* player) {
    PlayerStatus* status = player->status;
    s32 item = status->item;
    if (item == 0 && status->carried == 0) {
        PlayPlayerActionMotion(player->display, 0x25, player->targetId.kind, item, 0, 4);
    }
    player->timer = 0;
}

void BeginPlayerRecordInsertion(PlayerActor* player) {
    player->PlayTargetItemAction(0x1E);
}

void BeginPlayerRecordReturn(PlayerActor* player) {
    player->PlayTargetItemAction(0x23);
}

void BeginEmptyHandedPickup(PlayerActor* player) {
    player->PlayTargetItemAction(0x23);
}

void PlayMountedPlayerIdle(PlayerActor* player) {
    player->PlayTargetItemAction(0x54);
}

void FinishPlayerFoodInteraction(PlayerActor* player, StateEvent*) {
#ifdef AWL_HOST
    bool idle = gEventManager->script.Idle();
#else
    bool idle = Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
#endif
    if (idle) {
        ChangePlayerState(player, 0);
    }
}

s32 AcceptPlayerActionAndAdvance(PlayerActor* player, PlayerStateEvent* event) {
    if (PLAYER_EVENT_SENDER(event) == player->id) {
        return 3;
    }
    if (event->kind == 0x1C) {
        AdvancePlayerState(player);
        return 0;
    }
    return 3;
}

s32 AdvancePlayerOnActionComplete(PlayerActor* player, PlayerStateEvent* event) {
    if (PLAYER_EVENT_SENDER(event) == player->id) {
        return 3;
    }
    if (event->kind == 0x1C) {
        AdvancePlayerState(player);
        return 1;
    }
    return 3;
}
}
