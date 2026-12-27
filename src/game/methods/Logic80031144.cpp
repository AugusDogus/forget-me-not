#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/Scene.h"
#include "game/State.h"
#include "game/Task.h"
#include "game/Virtual.h"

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

extern "C" {
s32 SendActorMessage(ItemEvent*);
void ChangePlayerState(void*, s32);
void UpdatePlayerStaminaFromMotion(void*);
void DrainPlayerFullness(void*);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
u8 IsActorControlledByEvent(void*, s32);
void SetShadowGroundPoint(void*, const Vec&);
void* SetAnimationEventTrack(void*, u32);
void* SetMapSoundListenerPosition(void*, void*);
extern void* gMapSoundListener;
extern u8* gEventManager;
extern void* gShadowManager;
extern void* gSaveGame;
extern SceneController* gSceneController;
}

static inline u8 CanUpdate() {
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    return ready;
}

static inline void StopMovement(PlayerTasks* self) {
    if (Field<s32>(self, 0x1364) == 0x9A) {
        ItemEvent event(Field<s32>(self, 0x1388), 0x1B, Field<s32>(Field<void*>(self, 0x14), 4), 0);
        SendActorMessage(&event);
    }
    Field<f32>(self, 0x136C) = 0.0f;
    Field<f32>(self, 0x1370) = 0.0f;
    SetAnimationEventTrack(&Field<u8>(self, 0xC4), 0);
}

static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

extern "C" {
s32 BeginPlayerActorUpdate(PlayerTasks* self, u32 events) {
    Field<u32>(self, 0x1384) = events;
    if (!CanUpdate()) {
        s32 state = Field<s32>(self, 0x1364);
        if (state != 0xF && state != 0xB && state != 0xE && state != 0xD4 && state != 0xD7 &&
            state != 0xB8 && state != 0xCC) {
            StopMovement(self);
            if (!IsActorControlledByEvent(gEventManager + 0x60, 0)) {
                PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), 0, 0x35,
                            PrimaryItem(Field<void*>(self, 0x135C)),
                            SecondaryItem(Field<void*>(self, 0x135C)), 4,
                            30.0f * Field<f32>(self, 0x1370) / 1.5f);
            }
            ChangePlayerState(self, 0xF);
        }
    }
    if (Field<s32>(gSceneController->current, 4) == 1 && Field<s32>(self, 0x1364) != 0xF) {
        StopMovement(self);
        ChangePlayerState(self, 0xF);
    }

    (self->*lbl_802A3AA8[Field<s32>(self, 0x1364)].handlers[0])();
    if (!(events & 0x800)) {
        DrainPlayerFullness(Field<void*>(self, 0x135C));
        UpdatePlayerStaminaFromMotion(self);
    }
    void* data = gSaveGame;
    Vec* position = &self->position;
    Field<s32>(data, 0x2A290) = self->kind;
    Field<Vec>(data, 0x29C78) = self->position;
    Field<Vec>(data, 0x29F84) = self->heading;
    if (Field<s32>(gSaveGame, 0x2A290) == 1) {
        SetMapSoundListenerPosition(gMapSoundListener, position);
    }
    SetShadowGroundPoint(gShadowManager, *position);
    if (Field<s32>(self, 0x1364) == 2) {
        return 0;
    }
    gTasks->UpdateQueue::Register(self, 0x1010);
    return 0;
}

s32 TickPlayerActor(PlayerTasks* self, u32 events) {
    Field<u32>(self, 0x1384) = events;
    s32 state = Field<s32>(self, 0x1364);
    if (state != 0xF && !CanUpdate()) {
        return 0;
    }
    (self->*lbl_802A3AA8[state].handlers[1])();
    return 0;
}

s32 EndPlayerActorUpdate(PlayerTasks* self, u32 events) {
    Field<u32>(self, 0x1384) = events;
    s32 state = Field<s32>(self, 0x1364);
    if (state != 0xF && !CanUpdate()) {
        return 0;
    }
    (self->*lbl_802A3AA8[state].handlers[2])();
    return 0;
}

s32 LateUpdatePlayerActor(PlayerTasks* self, u32 events) {
    Field<u32>(self, 0x1384) = events;
    if (Field<u8>(gSaveGame, 0x29A01)) {
        switch (Field<s32>(self, 0x1364)) {
        case 2:
        case 0xB:
        case 0xE:
        case 0xF:
        case 0xD4:
        case 0xD7:
            break;
        case 0x83:
        case 0x84:
            if (Field<s32>(self, 0x138C) == 0x20) {
                break;
            }
        default:
            self->overlay.BeginUpdate(events);
            break;
        }
    }
    if (IsActorControlledByEvent(gEventManager + 0x60, 0)) {
        return 0;
    }
    self->display->flag = 0;
    const Vec minimum = {-1.0f, 0.0f, -1.0f};
    const Vec maximum = {1.0f, 2.0f, 1.0f};
    self->display->Update(self->position, self->heading, minimum, maximum, 0.0f);
    gTasks->DrawQueue::Register(self, 0x2002);
    return 0;
}
}
