#include "game/PlayerDirections.inl"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/PlayerCommands.inl"
typedef SaveGame SavedActors;

extern "C" {
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, u8, s32, s32, s32, Vec, f32, f32, f32);
s32 AdvancePlayerState(PlayerActor*);
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void RelaxActorDisplayGaze(ResidentSlot*, f32);
void UpdateSelectedCommandIcon(SlotDisplay::Screen*, s32);
u8 IsCurrentMotionFinished(const MotionSequence*);
void ClearMotionChildAttachment(MotionSequence*);
extern u32 padCopyStatus[];
}
#define CHILD_PLAYBACK(self) PLAYER_PLAYBACK(self)
#else
#define CHILD_PLAYBACK(self) ((self)->model + 0x54)
struct SavedActors {
    u8 data[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

extern "C" {
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void RelaxActorDisplayGaze(s32, f32);
void UpdateCommandSlotIcon(void*, s32, s32);
void UpdateSelectedCommandIcon(void*, s32);
void SetMotionSequenceSpeed(s32, f32);
u8 IsCurrentMotionFinished(s32);
void ClearMotionChildAttachment(s32);
extern u32 padCopyStatus[];
extern void* gEventManager;
extern SavedActors* gSaveGame;
extern SceneController* gSceneController;
}
#endif

namespace {
inline s32 HeldItem(const PlayerCommands::Status* status) {
    return status->item;
}

inline s32 CarriedActor(const PlayerCommands::Status* status) {
    return status->carried;
}

#ifdef AWL_HOST
typedef PlayerActor Actor;
using PlayerCommands::SetCommand;
#else
struct Actor {
    u8 data[0x14];
    PlayerCommands::ActorInfo* info;
    u8 data18[0x4C - 0x18];
    Vec position;
    Vec heading;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 dataC0[0xD0 - 0xC0];
    Vec* positionPtr;
    Vec* headingPtr;
    u8 dataD8[4];
    u8 commands[0x128 - 0xDC];
    u32 command[4];
    s32 mode;
    u8 data13C[0x1350 - 0x13C];
    u8 flag;
    u8 data1351[0x135C - 0x1351];
    PlayerCommands::Status* status;
    u8 data1360[0x1368 - 0x1360];
    s32 frame;
    u8 data136C[0x1388 - 0x136C];
    s32 target;
    s32 kind;
};
#endif

inline s32 Send(Actor* self, s32 kind = 0x1C, saddr data = 0) {
    TargetEvent event(self->target, PLAYER_COMMAND_FIELD(self, id, info->id), kind, data);
    return SendActorMessage(&event);
}

#ifndef AWL_HOST
inline void SetCommand(Actor* self, s32 slot, u32 command) {
    self->command[slot] = command;
    UpdateCommandSlotIcon(self->commands, slot, command);
}
#endif

inline void Finish(Actor* self) {
    Send(self);
    AdvancePlayerState(self);
}

inline void FinishMotion(Actor* self) {
    if (IsCurrentMotionFinished(CHILD_PLAYBACK(self))) {
        Finish(self);
    }
}

inline void Release(Actor* self, s32 next) {
    {
        TargetEvent event(CarriedActor(self->status), PLAYER_COMMAND_FIELD(self, id, info->id), 0x1C);
        SendActorMessage(&event);
    }
    ClearMotionChildAttachment(CHILD_PLAYBACK(self));
    self->status->carried = 0;
    ChangePlayerState(self, next);
}
} // namespace

extern "C" {
void FinishChildPickup(Actor* self, StateEvent*) {
    if (PLAYER_COMMAND_FIELD(self, timer, frame) >= 20) {
        Send(self);
        ChangePlayerState(self, 0xB0);
    }
}

void HandleHeldChildCommands(Actor* self, StateEvent*) {
    s32 result = 3;
    s32 next;
    self->target = self->status->carried;
    PLAYER_COMMAND_FIELD(self, targetId.kind, kind) = 0xE;
    SetCommand(self, 0, 3);
    SetCommand(self, 1, 0x1D);
    SetCommand(self, 2, 0x21);
    SetCommand(self, 3, 0x1F);
#ifdef AWL_HOST
    self->overlay.selection = 0xA;
    UpdateSelectedCommandIcon(&self->overlay, 0xA);
#else
    self->mode = 0xA;
    UpdateSelectedCommandIcon(self->commands, 0xA);
#endif
    u32 buttons = padCopyStatus[2];
    if (buttons & 0x10000) {
        result = Send(self, 0xF);
        next = 0xB5;
    } else if (buttons & 0x100) {
        result = Send(self, 6);
        next = 0xB7;
    } else if (buttons & 0x200) {
        PlayerCommands::Placement pose;
#ifdef AWL_HOST
        PlayerCommands::SetPlacement(self, pose);
#else
        pose.room = self->room;
        CopyVector(&pose.position, &self->heading);
        PSVECScale(&pose.position, &pose.position, 0.65f);
        PSVECAdd(&pose.position, &self->position, &pose.position);
        CopyVector(&pose.heading, &self->heading);
#endif
        result = Send(self, 0x10, reinterpret_cast<saddr>(&pose));
        PLAYER_COMMAND_FIELD(self, overlay.showSelection, flag) = 0;
        next = 0xB9;
    } else if (buttons & 0x400) {
        result = Send(self, 9);
        next = 0xB1;
    } else if (buttons & 0x800) {
        result = Send(self, 0x13);
        next = 0xB3;
    }
    switch (result) {
    case 0:
#ifdef AWL_HOST
        PlayerCommands::Advance(self, next);
#else
        StopPlayerMovement(self, 1);
        SetMotionSequenceSpeed(CHILD_PLAYBACK(self), 1.0f);
        ChangePlayerState(self, next);
#endif
        break;
    }
}

void FinishHeldChildXMotion(Actor* self, StateEvent*) {
    FinishMotion(self);
}

void FinishHeldChildYMotion(Actor* self, StateEvent*) {
    FinishMotion(self);
}

void FinishHeldChildStickUpMotion(Actor* self, StateEvent*) {
    FinishMotion(self);
}

void AdvanceHeldChildTalk(Actor* self, StateEvent*) {
    Finish(self);
}

void ResumeHoldingChildAfterTalk(Actor* self, StateEvent*) {
#ifdef AWL_HOST
    bool idle = gEventManager->script.Idle();
#else
    bool idle = Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
#endif
    if (!idle || gScreenEffects->fade.IsFading()) {
        return;
    }
#ifdef AWL_HOST
    self->motion.position = &self->position;
    self->motion.direction = &self->direction;
    PlayPlayerActionMotion(self->display, 0, self->targetId.kind, self->status->item, self->status->carried, 4);
    RelaxActorDisplayGaze(self->display, 1.0f);
#else
    self->positionPtr = &self->position;
    self->headingPtr = &self->heading;
    PlayPlayerActionMotion(self->model, 0, self->kind, HeldItem(self->status), CarriedActor(self->status), 4);
    RelaxActorDisplayGaze(self->model, 1.0f);
#endif
    ChangePlayerState(self, 0xB0);
}

void PlaceChildBeforeRest(Actor* self, StateEvent*) {
    PlayerCommands::Placement pose;
    pose.room = self->room;
    CopyVector(&pose.heading, &PLAYER_COMMAND_FIELD(self, direction, heading));
    FindNearbyMapPlacement(gMapWorld, &pose.position, self->room, self->position, 15, 3, 6, 0,
                           PLAYER_COMMAND_FIELD(self, direction, heading), 0.65f, 3.0f, 0.5f);
    Send(self, 0x10, reinterpret_cast<saddr>(&pose));
    AdvancePlayerState(self);
}

void ReleaseChildBeforeRest(Actor* self, StateEvent*) {
    if (IsCurrentMotionFinished(CHILD_PLAYBACK(self))) {
        Release(self, 0x21);
    }
}

void RequestChildReactionToSleepiness(Actor* self, StateEvent*) {
    if (IsCurrentMotionFinished(CHILD_PLAYBACK(self))) {
        Send(self, 6, -2);
        AdvancePlayerState(self);
    }
}

void NotifyChildAfterSleepinessWarning(Actor* self, StateEvent*) {
    Finish(self);
}

void ReleaseChildForCriticalStamina(Actor* self, StateEvent*) {
    if (PLAYER_COMMAND_FIELD(self, timer, frame) >= 20) {
        Release(self, 0x25);
    }
}

void ReleaseChildForPlayerCondition(Actor* self, StateEvent*) {
    if (PLAYER_COMMAND_FIELD(self, timer, frame) >= 20) {
        Release(self, 0x1B);
    }
}

void FinishPlayerRoomExit(Actor* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return;
    }
    if (self->status->carried == 0x3A || self->status->carried == 0x3B) {
        self->status->carried = 0;
        ClearMotionChildAttachment(CHILD_PLAYBACK(self));
    }
    RoomGroup group(static_cast<RoomId>(self->room));
    gSceneController->Request(4, false);
    const Vec& position = group.Position();
    SavedActors* actors = gSaveGame;
    actors->rooms[0] = 1;
    CopyVector(actors->positions, &position);
    const Vec& direction = group.Direction();
    CopyVector(gSaveGame->directions, &direction);
}
}
