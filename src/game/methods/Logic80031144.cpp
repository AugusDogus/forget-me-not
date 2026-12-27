#include "game/Directions.h"
#include "game/PlayerFields.h"
#include "game/MapObject.h"
#include "game/Scene.h"
#include "game/State.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/EventInterpreter.h"
typedef PlayerActor PlayerTasks;
#else
struct PlayerBody : MapObjectPose {
    f32 cosAngle;
    f32 radiusSquared;
};

struct PlayerDisplay : VirtualSlots<0, 0x10> {
    virtual void Update(const Vec&, const Vec&, Vec, Vec, f32) = 0;
};

struct PlayerFigure : PlayerDisplay {
    u8 data[0x15E - 4];
    u8 flag;
};

struct PlayerOverlay : Task {
    s32 BeginUpdate(u32 events);
};

struct PlayerTasks : PlayerBody, Task {
    PlayerFigure* display;
    u8 dataC0[0xDC - 0xC0];
    PlayerOverlay overlay;
};

// The first four callbacks in the player state table are called without a StateEvent.
typedef s32 (PlayerTasks::*PlayerHandler)();

struct PlayerStateEntry {
    PlayerHandler enter;
    PlayerHandler handlers[3];
    s32 (PlayerTasks::*onEvent)(StateEvent*);
};

extern PlayerStateEntry lbl_802A3AA8[];
#endif

struct ItemEvent {
    s32 sender;
    s32 type;
#ifdef AWL_HOST
    uaddr parameter;
#else
    u32 parameter;
#endif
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

extern "C" {
s32 SendActorMessage(ItemEvent*);
void ChangePlayerState(void*, s32);
void UpdatePlayerStaminaFromMotion(void*);
void DrainPlayerFullness(void*);
#ifdef AWL_HOST
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
#else
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
#endif
u8 IsActorControlledByEvent(void*, s32);
void SetShadowGroundPoint(void*, const Vec&);
#ifdef AWL_HOST
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
#else
void* SetAnimationEventTrack(void*, u32);
#endif
void* SetMapSoundListenerPosition(void*, void*);
extern void* gMapSoundListener;
#ifndef AWL_HOST
extern u8* gEventManager;
#endif
extern void* gShadowManager;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern SceneController* gSceneController;
}

static inline u8 CanUpdate() {
#ifdef AWL_HOST
    return gEventManager->script.Idle();
#else
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    return ready;
#endif
}

static inline void StopMovement(PlayerTasks* self) {
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0x9A) {
#ifdef AWL_HOST
        ItemEvent event(self->target, 0x1B, self->id, 0);
#else
        ItemEvent event(Field<s32>(self, 0x1388), 0x1B, Field<s32>(Field<void*>(self, 0x14), 4), 0);
#endif
        SendActorMessage(&event);
    }
    PLAYER_FIELD(self, targetSpeed, f32, 0x136C) = 0.0f;
    PLAYER_FIELD(self, speed, f32, 0x1370) = 0.0f;
#ifdef AWL_HOST
    SetAnimationEventTrack(&self->motion, NULL);
#else
    SetAnimationEventTrack(&Field<u8>(self, 0xC4), 0);
#endif
}

#ifndef AWL_HOST
static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

#endif

extern "C" {
s32 BeginPlayerActorUpdate(PlayerTasks* self, u32 events) {
    PLAYER_FIELD(self, events, u32, 0x1384) = events;
    if (!CanUpdate()) {
        s32 state = PLAYER_FIELD(self, state, s32, 0x1364);
        if (state != 0xF && state != 0xB && state != 0xE && state != 0xD4 && state != 0xD7 &&
            state != 0xB8 && state != 0xCC) {
            StopMovement(self);
#ifdef AWL_HOST
            if (!IsActorControlledByEvent(&gEventManager->script, 0)) {
                PlayPlayerActionMotionAtSpeed(self->display, 0, 0x35, self->status->item, self->status->carried, 4,
                                              30.0f * self->speed / 1.5f);
            }
#else
            if (!IsActorControlledByEvent(gEventManager + 0x60, 0)) {
                PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), 0, 0x35,
                            PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                            SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4,
                            30.0f * PLAYER_FIELD(self, speed, f32, 0x1370) / 1.5f);
            }
#endif
            ChangePlayerState(self, 0xF);
        }
    }
#ifdef AWL_HOST
    if (gSceneController->current->id == 1 && self->state != 0xF) {
#else
    if (Field<s32>(gSceneController->current, 4) == 1 && PLAYER_FIELD(self, state, s32, 0x1364) != 0xF) {
#endif
        StopMovement(self);
        ChangePlayerState(self, 0xF);
    }

#ifdef AWL_HOST
    (self->*objectSyosakuStateTable[self->state].handlers[0])(NULL);
#else
    (self->*lbl_802A3AA8[PLAYER_FIELD(self, state, s32, 0x1364)].handlers[0])();
#endif
    if (!(events & 0x800)) {
        DrainPlayerFullness(PLAYER_FIELD(self, status, void*, 0x135C));
        UpdatePlayerStaminaFromMotion(self);
    }
#ifdef AWL_HOST
    Vec* position = &self->position;
    gSaveGame->rooms[0] = self->room;
    gSaveGame->positions[0] = self->position;
    gSaveGame->directions[0] = self->direction;
    if (gSaveGame->rooms[0] == 1) {
#else
    void* data = gSaveGame;
    Vec* position = &self->position;
    Field<s32>(data, 0x2A290) = self->kind;
    Field<Vec>(data, 0x29C78) = self->position;
    Field<Vec>(data, 0x29F84) = self->heading;
    if (Field<s32>(gSaveGame, 0x2A290) == 1) {
#endif
        SetMapSoundListenerPosition(gMapSoundListener, position);
    }
    SetShadowGroundPoint(gShadowManager, *position);
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 2) {
        return 0;
    }
    gTasks->UpdateQueue::Register(self, 0x1010);
    return 0;
}

s32 TickPlayerActor(PlayerTasks* self, u32 events) {
    PLAYER_FIELD(self, events, u32, 0x1384) = events;
    s32 state = PLAYER_FIELD(self, state, s32, 0x1364);
    if (state != 0xF && !CanUpdate()) {
        return 0;
    }
#ifdef AWL_HOST
    (self->*objectSyosakuStateTable[state].handlers[1])(NULL);
#else
    (self->*lbl_802A3AA8[state].handlers[1])();
#endif
    return 0;
}

s32 EndPlayerActorUpdate(PlayerTasks* self, u32 events) {
    PLAYER_FIELD(self, events, u32, 0x1384) = events;
    s32 state = PLAYER_FIELD(self, state, s32, 0x1364);
    if (state != 0xF && !CanUpdate()) {
        return 0;
    }
#ifdef AWL_HOST
    (self->*objectSyosakuStateTable[state].handlers[2])(NULL);
#else
    (self->*lbl_802A3AA8[state].handlers[2])();
#endif
    return 0;
}

s32 LateUpdatePlayerActor(PlayerTasks* self, u32 events) {
    PLAYER_FIELD(self, events, u32, 0x1384) = events;
#ifdef AWL_HOST
    if (gSaveGame->flag29A01) {
#else
    if (Field<u8>(gSaveGame, 0x29A01)) {
#endif
        switch (PLAYER_FIELD(self, state, s32, 0x1364)) {
        case 2:
        case 0xB:
        case 0xE:
        case 0xF:
        case 0xD4:
        case 0xD7:
            break;
        case 0x83:
        case 0x84:
#ifdef AWL_HOST
            if (self->targetId.kind == 0x20) {
#else
            if (Field<s32>(self, 0x138C) == 0x20) {
#endif
                break;
            }
        default:
            self->overlay.BeginUpdate(events);
            break;
        }
    }
#ifdef AWL_HOST
    if (IsActorControlledByEvent(&gEventManager->script, 0)) {
        return 0;
    }
    self->display->testOcclusion = false;
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, 0)) {
        return 0;
    }
    self->display->flag = 0;
#endif
    const Vec minimum = {-1.0f, 0.0f, -1.0f};
    const Vec maximum = {1.0f, 2.0f, 1.0f};
#ifdef AWL_HOST
    self->display->Update(&self->position, &self->direction, &minimum, &maximum, 0.0f);
#else
    self->display->Update(self->position, self->heading, minimum, maximum, 0.0f);
#endif
    gTasks->DrawQueue::Register(self, 0x2002);
    return 0;
}
}
