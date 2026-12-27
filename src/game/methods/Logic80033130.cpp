#include "game/Directions.h"
#include "game/PlayerFields.h"
#include "game/FrameEvents.h"
#include "game/Rucksack.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/SaveGame.h"
#else
struct PlayerEvent {
    s32 sender;
    s32 type;
    s32 flags;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    PlayerEvent(s32 itemId, s32 eventType, s32 senderId)
        : sender(senderId), type(eventType), flags(0), state(0), item(itemId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~PlayerEvent() {}
};

#endif

extern "C" {
#ifdef AWL_HOST
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
s32 ChangePlayerState(void*, s32);
#else
s32 SendActorMessage(PlayerEvent*);
void SetActorDisplayHeldItem(s32, s32);
void ChangePlayerState(void*, s32);
extern void* gSaveGame;
#endif
void RefreshPlayerHeldItemModel(void*);
s32 AdvancePlayerState(void*);
void SetPlayerActionSkillGroup(void*, s32, s32);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
extern u32 padCopyStatus[];
}

static inline void SendItemEvent(void* self, s32 type) {
#ifdef AWL_HOST
    FieldEvent(Player(self).target, type, Player(self).id).Send();
#else
    PlayerEvent event(Field<s32>(self, 0x1388), type, Field<s32>(Field<void*>(self, 0x14), 4));
    SendActorMessage(&event);
#endif
}

static inline void ClearHeldItem(void* self) {
    ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
#ifdef AWL_HOST
    Player(self).status->item = NoItem;
#else
    Field<s32>(Field<void*>(self, 0x135C), 0x144) = NoItem;
#endif
    RefreshPlayerHeldItemModel(self);
}

static inline s32 HeldItem(void* self) {
#ifdef AWL_HOST
    return Player(self).status->item;
#else
    return Field<s32>(Field<void*>(self, 0x135C), 0x144);
#endif
}

extern "C" {
void FinishPlayerItemUse(void* self, StateEvent*) {
    switch (int(itemTable[HeldItem(self)].category)) {
    case 3:
        if (PLAYER_FIELD(self, timer, s32, 0x1368) < 60) {
            return;
        }
        break;
    case 6:
        if (!IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
            return;
        }
        break;
    default:
        if (PLAYER_FIELD(self, timer, s32, 0x1368) < 30) {
            return;
        }
        break;
    }

    s32 item = HeldItem(self);
    s32 category = itemTable[item].category;
    if (category == Seed) {
#ifdef AWL_HOST
        if (gSaveGame->rucksack.HasItem(item)) {
            gSaveGame->rucksack.Change(HeldItem(self), -1);
#else
        if (Field<Rucksack>(gSaveGame, 0x50).HasItem(item)) {
            Field<Rucksack>(gSaveGame, 0x50).Change(HeldItem(self), -1);
#endif
        } else {
            ClearHeldItem(self);
        }
    } else if (itemTable[item].flags & 0x10) {
        ClearHeldItem(self);
    }

    SendItemEvent(self, 0x1C);
    SetPlayerActionSkillGroup(PLAYER_FIELD(self, status, void*, 0x135C), 0, 0);
    ChangePlayerState(self, 0);
}

void FinishPlayerWateringCanRefill(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendItemEvent(self, 0x1C);
        SetPlayerActionSkillGroup(PLAYER_FIELD(self, status, void*, 0x135C), 0, 0);
        ChangePlayerState(self, 0);
    }
}

void AttachPlayerPickupItem(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendItemEvent(self, 0x1C);
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(PLAYER_FIELD(self, display, s32, 0xBC), PLAYER_FIELD(self, primary, s32, 0x1454));
        AdvancePlayerState(self);
    }
}

void FinishPlayerItemHandoff(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        SendItemEvent(self, 0x1C);
        ClearHeldItem(self);
        ChangePlayerState(self, 0);
    }
}

void FinishPlayerEggPlacement(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        SendItemEvent(self, 0x1C);
        ClearHeldItem(self);
        gClock->running = false;
        AdvancePlayerState(self);
    }
}

void TriggerPlayerTreeShake(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 10) {
        SendItemEvent(self, 0x1C);
        AdvancePlayerState(self);
    }
}

void HandlePlayerTreeShakeRetry(void* self, StateEvent*) {
    if (padCopyStatus[2] & 0x100) {
#ifdef AWL_HOST
        Player(self).display->playback.first = NULL;
#else
        Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
#endif
        ChangePlayerState(self, 0x7E);
    } else if (PLAYER_FIELD(self, timer, u32, 0x1368) >= 60) {
        SendItemEvent(self, 0x1B);
        ChangePlayerState(self, 1);
    }
}

void SetChildInfluenceFromTargetKind(void*, s32);
#ifdef AWL_HOST
f32 GetPlayerActionSpeedScale(PlayerStatus*, s32, s32);
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
#else
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
f32 GetPlayerActionSpeedScale(void*, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
#endif

void BeginPlayerItemPickup(void* self) {
    int variant = PLAYER_FIELD(self, targetId.kind, int, 0x138C);
    s32 action;
    if (variant == 0x14 || variant == 0x15) {
        action = 0x1C;
    } else {
        action = 0x1B;
    }

#ifdef AWL_HOST
    PlayerActor& actor = Player(self);
    AwardPlayerActionSkillPoints(actor.status, action, actor.status->item, variant, 1);
    f32 frame = GetPlayerActionSpeedScale(actor.status, action, actor.status->item);
    PlayPlayerActionMotionAtSpeed(actor.display, 0x22, variant, actor.status->item, 0, 4, frame);
#else
    void* items = Field<void*>(self, 0x135C);
    AwardPlayerActionSkillPoints(items, action, Field<s32>(items, 0x144), Field<s32>(self, 0x138C), 1);
    items = Field<void*>(self, 0x135C);
    f32 frame = GetPlayerActionSpeedScale(items, action, Field<s32>(items, 0x144));
    PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), 0x22, Field<s32>(self, 0x138C),
                Field<s32>(Field<void*>(self, 0x135C), 0x144), 0, 4, frame);
#endif
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    SetChildInfluenceFromTargetKind(self, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
    RefreshPlayerHeldItemModel(self);
}
}
