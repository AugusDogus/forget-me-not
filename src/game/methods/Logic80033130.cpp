#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Rucksack.h"
#include "game/State.h"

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

extern "C" {
s32 SendActorMessage(PlayerEvent*);
void RefreshPlayerHeldItemModel(void*);
void ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
void SetPlayerActionSkillGroup(void*, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
extern void* gSaveGame;
extern u32 padCopyStatus[];
}

static inline void SendItemEvent(void* self, s32 type) {
    PlayerEvent event(Field<s32>(self, 0x1388), type, Field<s32>(Field<void*>(self, 0x14), 4));
    SendActorMessage(&event);
}

static inline void ClearHeldItem(void* self) {
    ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
    Field<s32>(Field<void*>(self, 0x135C), 0x144) = NoItem;
    RefreshPlayerHeldItemModel(self);
}

static inline s32 HeldItem(void* self) {
    return Field<s32>(Field<void*>(self, 0x135C), 0x144);
}

extern "C" {
void FinishPlayerItemUse(void* self, StateEvent*) {
    switch (int(itemTable[HeldItem(self)].category)) {
    case 3:
        if (Field<s32>(self, 0x1368) < 60) {
            return;
        }
        break;
    case 6:
        if (!IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
            return;
        }
        break;
    default:
        if (Field<s32>(self, 0x1368) < 30) {
            return;
        }
        break;
    }

    s32 item = HeldItem(self);
    s32 category = itemTable[item].category;
    if (category == Seed) {
        if (Field<Rucksack>(gSaveGame, 0x50).HasItem(item)) {
            Field<Rucksack>(gSaveGame, 0x50).Change(HeldItem(self), -1);
        } else {
            ClearHeldItem(self);
        }
    } else if (itemTable[item].flags & 0x10) {
        ClearHeldItem(self);
    }

    SendItemEvent(self, 0x1C);
    SetPlayerActionSkillGroup(Field<void*>(self, 0x135C), 0, 0);
    ChangePlayerState(self, 0);
}

void FinishPlayerWateringCanRefill(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendItemEvent(self, 0x1C);
        SetPlayerActionSkillGroup(Field<void*>(self, 0x135C), 0, 0);
        ChangePlayerState(self, 0);
    }
}

void AttachPlayerPickupItem(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendItemEvent(self, 0x1C);
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
        AdvancePlayerState(self);
    }
}

void FinishPlayerItemHandoff(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        SendItemEvent(self, 0x1C);
        ClearHeldItem(self);
        ChangePlayerState(self, 0);
    }
}

void FinishPlayerEggPlacement(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        SendItemEvent(self, 0x1C);
        ClearHeldItem(self);
        gClock->running = false;
        AdvancePlayerState(self);
    }
}

void TriggerPlayerTreeShake(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 10) {
        SendItemEvent(self, 0x1C);
        AdvancePlayerState(self);
    }
}

void HandlePlayerTreeShakeRetry(void* self, StateEvent*) {
    if (padCopyStatus[2] & 0x100) {
        Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
        ChangePlayerState(self, 0x7E);
    } else if (Field<u32>(self, 0x1368) >= 60) {
        SendItemEvent(self, 0x1B);
        ChangePlayerState(self, 1);
    }
}

void SetChildInfluenceFromTargetKind(void*, s32);
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
f32 GetPlayerActionSpeedScale(void*, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);

void BeginPlayerItemPickup(void* self) {
    int variant = Field<int>(self, 0x138C);
    s32 action;
    if (variant == 0x14 || variant == 0x15) {
        action = 0x1C;
    } else {
        action = 0x1B;
    }

    void* items = Field<void*>(self, 0x135C);
    AwardPlayerActionSkillPoints(items, action, Field<s32>(items, 0x144), Field<s32>(self, 0x138C), 1);
    items = Field<void*>(self, 0x135C);
    f32 frame = GetPlayerActionSpeedScale(items, action, Field<s32>(items, 0x144));
    PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), 0x22, Field<s32>(self, 0x138C),
                Field<s32>(Field<void*>(self, 0x135C), 0x144), 0, 4, frame);
    Field<s32>(self, 0x1368) = 0;
    SetChildInfluenceFromTargetKind(self, Field<s32>(self, 0x138C));
    ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
    RefreshPlayerHeldItemModel(self);
}
}
