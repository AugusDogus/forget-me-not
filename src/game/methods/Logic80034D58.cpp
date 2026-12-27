#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/State.h"

struct ItemEvent {
    s32 sender;
    s32 type;
    u32 parameter;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ItemEvent(s32 itemId, s32 eventType, s32 senderId, u32 param)
        : sender(senderId), type(eventType), parameter(param), state(0), item(itemId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~ItemEvent() {}
};

struct ItemLocation {
    s32 room;
    Vec position;
    Vec direction;
    u8 reserved[4];
};

extern "C" {
void SpawnMapItem(void*, s32, s32, const Vec*, const Vec*);
s32 SendActorMessage(ItemEvent*);
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);
void RefreshPlayerHeldItemModel(void*);
void ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
void GetItemScatterPosition(void*, Vec*, const Vec*, const Vec*, s32);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
s32 StopMatchingSoundEffect(void*, s32, s32);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
extern void* gRuntimeState;
extern void* gEventManager;
extern void* gDialogTask;
extern void* gSoundManager;
extern void* gMapItemObjects;
}

static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline s32 SendItemEvent(void* self, s32 item, s32 type, u32 parameter = 0) {
    ItemEvent event(item, type, Field<s32>(Field<void*>(self, 0x14), 4), parameter);
    return SendActorMessage(&event);
}

static inline s32 SendSecondary(void* self, s32 type, u32 parameter = 0) {
    ItemEvent event(SecondaryItem(Field<void*>(self, 0x135C)), type,
                    Field<s32>(Field<void*>(self, 0x14), 4), parameter);
    return SendActorMessage(&event);
}

static inline s32 FinishItem(void* self) {
    return SendItemEvent(self, Field<s32>(self, 0x1388), 0x1C);
}

extern "C" {
void FinishPlayerActionMessage(void* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) == 0) {
        gClock->running = true;
        if (Field<u8>(gRuntimeState, 0x3F2)) {
            ChangePlayerState(self, 0x12);
            Field<s32>(self, 0x1388) = Field<s32>(gRuntimeState, 0x3DC);
            SendItemEvent(self, Field<s32>(self, 0x1388), 0x31, 0xD);
        } else {
            ChangePlayerState(self, 0);
        }
    }
}

void SignalPlayerDialogueTarget(void* self, StateEvent*) {
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    if (ready && (SecondaryItem(Field<void*>(self, 0x135C)) == 2 ||
                  (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54) && Field<s32>(self, 0x1368) >= 10))) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerCheckTarget(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) > 1) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerOfferTarget(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void FinishPlayerActorPickup(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        FinishItem(self);
        ChangePlayerState(self, 0);
    }
}

void SignalPickupAndWaitForReply(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void FinishPlayerPutDown(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        SendSecondary(self, 0x1C);
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        Field<s32>(Field<void*>(self, 0x135C), 0x148) = 0;
        switch (Field<s32>(self, 0x1364)) {
        case 0x1D:
        case 0x20:
        case 0x24:
            AdvancePlayerState(self);
            break;
        default:
            ChangePlayerState(self, 0);
            break;
        }
    }
}

void RequestNearbyActorPlacement(void* self, StateEvent*) {
    ItemLocation location;
    location.room = Field<s32>(self, 0x64);
    location.direction = Field<Vec>(self, 0x58);
    FindNearbyMapPlacement(gMapWorld, &location.position, Field<s32>(self, 0x64), Field<Vec>(self, 0x4C), 15,
                3, 6, 0, Field<Vec>(self, 0x58), 0.65f, 3.0f, 0.5f);
    SendSecondary(self, 0x10, reinterpret_cast<u32>(&location));
    AdvancePlayerState(self);
}

void FinishPlayerPetting(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        FinishItem(self);
        ChangePlayerState(self, 0);
    }
}

void SignalPlayerWashTarget(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) >= 20) {
        if (FinishItem(self) == 1) {
            ChangePlayerState(self, 0);
        } else {
            AdvancePlayerState(self);
        }
    }
}

void SignalPlayerBirdThrow(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerForcedDrop(void* self, StateEvent*) {
    SendSecondary(self, 0x1C);
    AdvancePlayerState(self);
}

void NotifyPlayerTalkTarget(void* self, StateEvent*) {
    if (Field<s32>(self, 0x1368) > 1) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerMilking(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void CollectPlayerMilkYield(void* self, StateEvent*) {
    if (!IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        return;
    }
    --Field<u32>(self, 0x14A8);
    if (Field<u32>(self, 0x14A8) == 0 && PrimaryItem(Field<void*>(self, 0x135C)) == 0) {
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = Field<s32>(self, 0x14A4);
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
    } else {
        Vec point;
        Vec* direction = &Field<Vec>(self, 0x58);
        GetItemScatterPosition(self, &point, &Field<Vec>(self, 0x4C), direction, Field<s32>(self, 0x1368));
        ++Field<s32>(self, 0x1368);
        SpawnMapItem(gMapItemObjects, Field<s32>(self, 0x14A4), Field<s32>(self, 0x64), &point,
                    direction);
    }
    if (Field<u32>(self, 0x14A8) == 0) {
        FinishItem(self);
        PlayPlayerActionMotion(Field<s32>(self, 0xBC), 0x32, Field<s32>(self, 0x138C),
                    PrimaryItem(Field<void*>(self, 0x135C)),
                    SecondaryItem(Field<void*>(self, 0x135C)), 4);
        StopMatchingSoundEffect(gSoundManager, 0x118, 0);
        StopMatchingSoundEffect(gSoundManager, 0x119, 0);
        ChangePlayerState(self, 0);
    } else {
        Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
        ChangePlayerState(self, 0x96);
    }
}
}
