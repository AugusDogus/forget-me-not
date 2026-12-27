#include "game/Directions.h"
#include "game/PlayerFields.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RuntimeState.h"
#endif

struct ItemEvent {
    s32 sender;
    s32 type;
    uaddr parameter;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ItemEvent(s32 itemId, s32 eventType, s32 senderId, uaddr param)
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
#ifdef AWL_HOST
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
bool IsDialogueWindowActive();
#else
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
#endif
s32 StopMatchingSoundEffect(void*, s32, s32);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gEventManager;
extern void* gDialogTask;
#endif
extern void* gSoundManager;
extern void* gMapItemObjects;
}

#ifdef AWL_HOST
static inline s32 SendItemEvent(void* self, s32 item, s32 type, uaddr parameter = 0) {
    ItemEvent event(item, type, Player(self).id, parameter);
    return SendActorMessage(&event);
}

static inline s32 SendSecondary(void* self, s32 type, uaddr parameter = 0) {
    return SendItemEvent(self, Player(self).status->carried, type, parameter);
}

static inline s32 PrimaryItem(const PlayerStatus* status) {
    return status->item;
}

static inline s32 SecondaryItem(const PlayerStatus* status) {
    return status->carried;
}
#else
static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline s32 SendItemEvent(void* self, s32 item, s32 type, uaddr parameter = 0) {
    ItemEvent event(item, type, Field<s32>(Field<void*>(self, 0x14), 4), parameter);
    return SendActorMessage(&event);
}

static inline s32 SendSecondary(void* self, s32 type, uaddr parameter = 0) {
    ItemEvent event(SecondaryItem(Field<void*>(self, 0x135C)), type,
                    Field<s32>(Field<void*>(self, 0x14), 4), parameter);
    return SendActorMessage(&event);
}

#endif

static inline s32 FinishItem(void* self) {
    return SendItemEvent(self, PLAYER_FIELD(self, target, s32, 0x1388), 0x1C);
}

extern "C" {
void FinishPlayerActionMessage(void* self, StateEvent*) {
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) == 0) {
#endif
        gClock->running = true;
#ifdef AWL_HOST
        if (gRuntimeState->field3F2) {
            ChangePlayerState(self, 0x12);
            Player(self).target = gRuntimeState->field3DC;
#else
        if (Field<u8>(gRuntimeState, 0x3F2)) {
            ChangePlayerState(self, 0x12);
            Field<s32>(self, 0x1388) = Field<s32>(gRuntimeState, 0x3DC);
#endif
            SendItemEvent(self, PLAYER_FIELD(self, target, s32, 0x1388), 0x31, 0xD);
        } else {
            ChangePlayerState(self, 0);
        }
    }
}

void SignalPlayerDialogueTarget(void* self, StateEvent*) {
#ifdef AWL_HOST
    bool ready = gEventManager->script.Idle();
#else
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
#endif
    if (ready && (SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) == 2 ||
                  (IsCurrentMotionFinished(PLAYER_PLAYBACK(self)) && PLAYER_FIELD(self, timer, s32, 0x1368) >= 10))) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerCheckTarget(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) > 1) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerOfferTarget(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void FinishPlayerActorPickup(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        FinishItem(self);
        ChangePlayerState(self, 0);
    }
}

void SignalPickupAndWaitForReply(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void FinishPlayerPutDown(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        SendSecondary(self, 0x1C);
        ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
#ifdef AWL_HOST
        Player(self).status->carried = 0;
#else
        Field<s32>(Field<void*>(self, 0x135C), 0x148) = 0;
#endif
        switch (PLAYER_FIELD(self, state, s32, 0x1364)) {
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
    location.room = PLAYER_FIELD(self, room, s32, 0x64);
    location.direction = PLAYER_FIELD(self, direction, Vec, 0x58);
    FindNearbyMapPlacement(gMapWorld, &location.position, PLAYER_FIELD(self, room, s32, 0x64),
                           PLAYER_FIELD(self, position, Vec, 0x4C), 15, 3, 6, 0,
                           PLAYER_FIELD(self, direction, Vec, 0x58), 0.65f, 3.0f, 0.5f);
    SendSecondary(self, 0x10, reinterpret_cast<uaddr>(&location));
    AdvancePlayerState(self);
}

void FinishPlayerPetting(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        FinishItem(self);
        ChangePlayerState(self, 0);
    }
}

void SignalPlayerWashTarget(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) >= 20) {
        if (FinishItem(self) == 1) {
            ChangePlayerState(self, 0);
        } else {
            AdvancePlayerState(self);
        }
    }
}

void SignalPlayerBirdThrow(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerForcedDrop(void* self, StateEvent*) {
    SendSecondary(self, 0x1C);
    AdvancePlayerState(self);
}

void NotifyPlayerTalkTarget(void* self, StateEvent*) {
    if (PLAYER_FIELD(self, timer, s32, 0x1368) > 1) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerMilking(void* self, StateEvent*) {
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        FinishItem(self);
        AdvancePlayerState(self);
    }
}

void CollectPlayerMilkYield(void* self, StateEvent*) {
    if (!IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        return;
    }
    --PLAYER_FIELD(self, milkCount, u32, 0x14A8);
    if (PLAYER_FIELD(self, milkCount, u32, 0x14A8) == 0 && PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) == 0) {
#ifdef AWL_HOST
        Player(self).status->item = Player(self).milkItem;
#else
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = Field<s32>(self, 0x14A4);
#endif
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(PLAYER_FIELD(self, display, s32, 0xBC), PLAYER_FIELD(self, primary, s32, 0x1454));
    } else {
        Vec point;
        Vec* direction = &PLAYER_FIELD(self, direction, Vec, 0x58);
        GetItemScatterPosition(self, &point, &PLAYER_FIELD(self, position, Vec, 0x4C), direction,
                               PLAYER_FIELD(self, timer, s32, 0x1368));
        ++PLAYER_FIELD(self, timer, s32, 0x1368);
        SpawnMapItem(gMapItemObjects, PLAYER_FIELD(self, milkItem, s32, 0x14A4),
                     PLAYER_FIELD(self, room, s32, 0x64), &point, direction);
    }
    if (PLAYER_FIELD(self, milkCount, u32, 0x14A8) == 0) {
        FinishItem(self);
        PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), 0x32, PLAYER_FIELD(self, targetId.kind, s32, 0x138C),
                    PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                    SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4);
        StopMatchingSoundEffect(gSoundManager, 0x118, 0);
        StopMatchingSoundEffect(gSoundManager, 0x119, 0);
        ChangePlayerState(self, 0);
    } else {
#ifdef AWL_HOST
        Player(self).display->playback.first = NULL;
#else
        Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
#endif
        ChangePlayerState(self, 0x96);
    }
}
}
