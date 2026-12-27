#include "game/Directions.h"
#include "game/Field.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

struct ActorPose {
    u8 data[0x3BC];
    s32 actor;
    Vec position;
    Vec heading;
    f32 speed;
    s32 target;
    u8 reserved[0x3F2 - 0x3E0];
    u8 flag;
};

extern "C" {
s32 SetActorPosition(void*, void*);
s32 ChangePlayerState(void*, s32);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void UpdateCommandSlotIcon(void*, s32, s32);
u8 IsCurrentMotionFinished(s32);
void ClearMotionChildAttachment(s32);
extern u32 padCopyStatus[];
extern ActorPose* gRuntimeState;
}

inline ActionChoices::ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                                    s32 kind, s32 index, s32 mode, ItemId item)
    : room(room), position(*position), facing(*facing), id(kind, index), mode(mode), item(item),
      carried(0) {
    s32 source, target;
    switch (special) {
    default:
    case 0:
        source = GetItemCommandSource(this);
        target = GetPlayerCommandTarget(this, mode, room, position);
        break;
    case 1:
        source = GetItemCommandSource(this);
        target = GetMountedCommandTarget(this);
        break;
    }
    ResolvePlayerCommands(this, source, target);
}

namespace {
inline s32 HeldItem(const PlayerCommands::Status* status) {
    return status->item;
}

inline s32 CarriedActor(const PlayerCommands::Status* status) {
    return status->carried;
}

struct Actor {
    u8 data[0x4C];
    Vec position;
    Vec facing;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 dataC0[0xDC - 0xC0];
    u8 commands[0x128 - 0xDC];
    s32 command[4];
    u8 data138[0x135C - 0x138];
    PlayerCommands::Status* status;
    u8 data1360[0x1388 - 0x1360];
    s32 target;
    u8 data138C[0x145C - 0x138C];
    u8 flag;
    u8 data145D[0x14C0 - 0x145D];
    s32 message;
    s32 argument;
    u8 data14C8[0x14E0 - 0x14C8];
    u8 finished;

    s32 Id() const {
        return Field<s32>(Field<void*>(this, 0x14), 4);
    }

    void SetCommand(s32 slot, s32 action) {
        command[slot] = action;
        UpdateCommandSlotIcon(commands, slot, action);
    }

    s32 Send(s32 kind, s32 data = 0) {
        TargetEvent event(target, Id(), kind, data);
        return SendActorMessage(&event);
    }
};
} // namespace

extern "C" {
void HandlePlayerDismountCommand(Actor* self, StateEvent*) {
    self->SetCommand(1, 0);
    self->SetCommand(3, 0);
    self->SetCommand(2, 0x66);
    if (0.0f != gRuntimeState->speed) {
        self->SetCommand(0, 0);
        return;
    }

    ActionChoices choices(self->room, &self->position, &self->facing, 1, -1, -1, 4, NoItem);
    s32 action = choices.aCommand;
    self->SetCommand(0, action);
    u32 buttons = padCopyStatus[2];
    self->target = gRuntimeState->target;
    s32 side = FindPlayerDismountPosition(self->status);
    // The fixed choices select command 0x16 and the status starts enabled.
    s32 result, next;
    if (buttons & 0x100) {
        switch (action) {
        case 0x16:
            if (self->status->enabled) {
                if (side == 0) {
                    next = 0x14;
                } else if (side == 1) {
                    next = 0x13;
                } else {
                    self->message = 0x33;
                    self->argument = 0x1D7;
                    ChangePlayerState(self, 0x2A);
                    self->Send(0x31, 0x11);
                    return;
                }
                result = self->Send(8);
            }
            break;
        }
    } else {
        return;
    }
    if (result == 0) {
        ChangePlayerState(self, next);
    }
}

void FinishPlayerDismount(Actor* self, StateEvent*) {
    if (IsCurrentMotionFinished(self->model + 0x54)) {
        {
            TargetEvent event(gRuntimeState->target, self->Id(), 0x1C);
            SendActorMessage(&event);
        }
        ActorPose* pose = gRuntimeState;
        Vec destination, position, direction;
        CopyVector(&destination, &self->status->destination);
        CopyVector(&position, &pose->position);
        PSVECSubtract(&position, &destination, &direction);
        PSVECNormalize(&direction, &direction);
        CopyVector(&self->facing, &direction);
        SetActorPosition(self->data + 0x30, &self->status->destination);
        self->flag = 0;
        ChangePlayerState(self, 0);
        PlayPlayerActionMotion(self->model, 1, 0x35, HeldItem(self->status), CarriedActor(self->status), 4);
        self->finished = 1;
        gRuntimeState->flag = 0;
        ClearMotionChildAttachment(gRuntimeState->actor + 0x54);
    }
}
}
