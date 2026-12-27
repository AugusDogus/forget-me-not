#include "game/PlayerDirections.inl"
#include "game/PlayerFields.h"
#include "game/Item.h"
#include "game/Room.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

#ifdef AWL_HOST
#include "game/PlayerCommands.inl"
#else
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

inline ActionChoices::ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                                    s32 kind, s32 index, s32 mode, CarriedActorId carried)
    : room(room), position(*position), facing(*facing), id(kind, index), mode(mode), item(0),
      carried(carried) {
    s32 source, target;
    switch (special) {
    default:
    case 0:
        source = GetCarriedActorCommandSource(this);
        target = GetPlayerCommandTarget(this, mode, room, position);
        break;
    case 1:
        source = GetCarriedActorCommandSource(this);
        target = GetMountedCommandTarget(this);
        break;
    }
    ResolvePlayerCommands(this, source, target);
    if (id.kind == 0x1E) {
        MapChangePoint point(id.index);
        if (!CanCarryActorThroughMapChange(this, &point)) {
            ++aCommand;
        }
    }
}

#endif

extern "C" {
#ifndef AWL_HOST
s32 GetBaseToolId(s32);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
void UpdateCommandSlotIcon(void*, s32, s32);
void SetMotionSequenceSpeed(s32, f32);
extern void* gRuntimeState;
extern u8* gSaveGame;
#endif
void SetReportResult(void*, s32);
void SetDialogueNumber(void*, s32, s32);
extern u32 padCopyStatus[];
extern void* gDialogTask;
}

namespace {
inline s32 HeldItem(const PlayerCommands::Status* status) {
    return status->item;
}

inline s32 CarriedActor(const PlayerCommands::Status* status) {
    return status->carried;
}

#ifdef AWL_HOST
typedef PlayerActor Actor;
using PlayerCommands::Advance;
using PlayerCommands::Count;
using PlayerCommands::SetCommand;
using PlayerCommands::SetPlacement;

inline s32 Send(Actor* self, s32 to, s32 kind, saddr data = 0, s32 item = 0) {
    TargetEvent event(to, self->id, kind, data, item);
    return SendActorMessage(&event);
}
#else
struct Actor {
    u8 data[0x14];
    PlayerCommands::ActorInfo* info;
    u8 data18[0x4C - 0x18];
    Vec position;
    Vec direction;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 dataC0[0xDC - 0xC0];
    u8 commands[0x128 - 0xDC];
    u32 command[4];
    u8 data138[0x1350 - 0x138];
    u8 flag;
    u8 data1351[0x135C - 0x1351];
    PlayerCommands::Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 events;
    s32 target;
    PlayerTarget targetId;
    u8 data1394[0x14C0 - 0x1394];
    s32 message;
    s32 argument;

    s32 Room() const {
        return room;
    }
};

inline s32 Send(Actor* self, s32 to, s32 kind, saddr data = 0, s32 item = 0) {
    TargetEvent event(to, self->info->id, kind, data, static_cast<ItemId>(item));
    return SendActorMessage(&event);
}

inline void SetCommand(Actor* self, s32 slot, u32 command) {
    self->command[slot] = command;
    UpdateCommandSlotIcon(self->commands, slot, command);
}

inline void Advance(Actor* self, s32 next) {
    StopPlayerMovement(self, 1);
    SetMotionSequenceSpeed(self->model + 0x54, 1.0f);
    ChangePlayerState(self, next);
}

inline void SetPlacement(Actor* self, PlayerCommands::Placement& pose) {
    pose.room = self->room;
    CopyVector(&pose.position, &PLAYER_FIELD(self, direction, Vec, 0x58));
    PSVECScale(&pose.position, &pose.position, 0.65f);
    PSVECAdd(&pose.position, &PLAYER_FIELD(self, position, Vec, 0x4C), &pose.position);
    CopyVector(&pose.heading, &PLAYER_FIELD(self, direction, Vec, 0x58));
}

inline s32 Count(s32 item) {
    s32 index = GetBaseToolId(item) - 0x4EC;
    return Field<s16>(gSaveGame + 0x27E4C, index * 2);
}
#endif
} // namespace

extern "C" void HandleDigsiteCommands(Actor* self, StateEvent*) {
    s32 carried = self->status->carried;
    if (self->events & 0x800) {
        return;
    }
    Vec position, heading;
    s32 target, kind = 0, mode;
    PlayerTarget id(-1, -1);
    u8 found =
        FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                               PLAYER_COMMAND_FIELD(self, group, info->room), 0, &self->position,
                               &self->direction, 0.785398163f, 0.0f, 3.0f);
    s32 aCommand = 0;
    if (found) {
        if (target >= 0x4B5 && target < 0x534) {
            aCommand = 0x2F;
            Send(self, target, 0x2D);
        } else if (id.kind == 0x1F) {
            aCommand = 0x5F;
        } else if (id.kind == 0x10) {
            aCommand = 1;
        }
    }
    SetCommand(self, 0, aCommand);
    SetCommand(self, 1, 0);
    SetCommand(self, 3, 0);
    SetCommand(self, 2, 0);
    PLAYER_COMMAND_FIELD(self, overlay.showSelection, flag) = 0;
#ifdef AWL_HOST
    gRuntimeState->field564 = found ? id.kind : 0x35;
#else
    void* context = gRuntimeState;
    if (found) {
        Field<s32>(context, 0x564) = id.kind;
    } else {
        Field<s32>(context, 0x564) = 0x35;
    }
#endif
    self->target = target;
    self->targetId.kind = id.kind;

    s32 next, result;
    if (padCopyStatus[2] & 0x100) {
#ifdef AWL_HOST
        ReportRecord* record = &gSaveGame->report;
#else
        void* record = gSaveGame + 0x14C04;
#endif
        switch (aCommand) {
        case 0x2F:
            result = Send(self, target, 0x18);
            next = 0xDB;
            break;
        case 0x5F:
            SetReportResult(record, 1);
            result = 3;
            break;
        case 4:
            result = Send(self, target, 6, -1);
            next = 0x92;
            break;
        case 3:
            target = carried;
            self->target = carried;
            // fall through
        case 1:
            result = Send(self, target, 6);
            next = 9;
            break;
        case 11:
            result = Send(self, target, 6);
            next = 0xC;
            break;
        case 5:
            result = Send(self, target, 6);
            next = 0x92;
            break;
        default:
            result = 3;
            break;
        }

        switch (result) {
        case 0:
            Advance(self, next);
            break;
        case 1:
            break;
        case 2:
            self->target = FallbackActor;
            Advance(self, next);
            break;
        }
    }
}

extern "C" void DispatchFishingSessionCommands(Actor* self, StateEvent*) {
    s32 carried = CarriedActor(self->status);
    s32 item = HeldItem(self->status);
    if (self->events & 0x800) {
        return;
    }

    Vec position, heading;
    s32 target, kind = 0, mode;
    PlayerTarget id(-1, -1);
    u8 found = FindNearestActorTarget(gItemGroups, &target, &kind, &id, &position, &heading, &mode,
                           PLAYER_COMMAND_FIELD(self, group, info->room), 0x600, &PLAYER_FIELD(self, position, Vec, 0x4C),
                           &PLAYER_FIELD(self, direction, Vec, 0x58), 0.785398163f, 0.0f, 3.0f);
    if (!found && carried != 0) {
        target = carried;
    }
    s32 result;
    s32 aCommand, yCommand, slot2Command;
    if (carried) {
        ActionChoices choices(PLAYER_COMMAND_FIELD(self, room, Room()), &PLAYER_FIELD(self, position, Vec, 0x4C),
                              &PLAYER_FIELD(self, direction, Vec, 0x58), 0,
                              id.Kind(), id.Index(), mode, static_cast<CarriedActorId>(carried));
        aCommand = choices.aCommand;
        yCommand = choices.yCommand;
        slot2Command = choices.slot2Command;
    } else {
        ActionChoices choices(PLAYER_COMMAND_FIELD(self, room, Room()), &PLAYER_FIELD(self, position, Vec, 0x4C),
                              &PLAYER_FIELD(self, direction, Vec, 0x58), 0,
                              id.Kind(), id.Index(), mode, static_cast<ItemId>(item));
        aCommand = choices.aCommand;
        yCommand = choices.yCommand;
        slot2Command = choices.slot2Command;
    }
    switch (aCommand) {
    case 13:
    case 15:
    case 16:
    case 18:
    case 19:
    case 20:
    case 38:
    case 40:
    case 41:
    case 42:
    case 43:
    case 45:
    case 48:
    case 97:
        aCommand = 0;
        break;
    }
    switch (yCommand) {
    case 25:
        yCommand = 0;
        break;
    }
    SetCommand(self, 0, aCommand);
    SetCommand(self, 1, 0);
    SetCommand(self, 3, yCommand);
    SetCommand(self, 2, slot2Command);
    PLAYER_COMMAND_FIELD(self, overlay.showSelection, flag) = 0;
#ifdef AWL_HOST
    gRuntimeState->field564 = found ? id.kind : 0x35;
#else
    void* context = gRuntimeState;
    if (found) {
        Field<s32>(context, 0x564) = id.kind;
    } else {
        Field<s32>(context, 0x564) = 0x35;
    }
#endif
    self->target = target;
    self->targetId.kind = id.kind;

    s32 next;
    if (padCopyStatus[2] & 0x100) {
        switch (aCommand) {
        case 4:
            result = Send(self, target, 6, -1);
            next = 0x92;
            break;
        case 3:
            target = carried;
            self->target = carried;
            // fall through
        case 1:
            result = Send(self, target, 6);
            next = 9;
            break;
        case 11:
            result = Send(self, target, 6);
            next = 0xC;
            break;
        case 2:
        case 5:
        case 12:
            result = Send(self, target, 6);
            next = 0x92;
            break;
        case 14:
            result = Send(self, target, 4, 0, item);
            next = 0x81;
            break;
        case 27:
        case 28:
            result = Send(self, target, 3);
            next = 0x7B;
            break;
        case 23:
        case 34:
        case 50: {
            s32 held;
            if (carried == 0 && item == 0) {
                held = 0;
            } else {
                held = 1;
            }
            result = Send(self, target, 0xA, held, item);
            next = 0x83;
            break;
        }
        case 24:
            self->message = 0x3B;
            self->argument = self->status->item;
            result = 0;
            if (static_cast<s32>(itemTable[self->status->item].category) == 3) {
                SetDialogueNumber(gDialogTask, 0, Count(self->status->item));
            }
            self->message = 0x3B;
            self->argument = self->status->item;
            next = 0x2A;
            break;
        case 7:
            result = Send(self, target, 0xD);
            next = 0x86;
            break;
        case 6:
            result = Send(self, target, 0xC);
            next = 0x85;
            break;
        case 29: {
            PlayerCommands::Placement pose;
            SetPlacement(self, pose);
            result = Send(self, carried, 0x10, reinterpret_cast<saddr>(&pose));
            next = 0x88;
            break;
        }
        case 44:
            result = Send(self, target, 2, 1, item);
            next = 0xA4;
            break;
        case 35:
            result = Send(self, target, 2, 1, item);
            next = 0x7D;
            break;
        case 36:
            result = Send(self, target, 3);
            next = 0x7B;
            break;
        case 37:
            result = Send(self, target, 3);
            next = 0xAA;
            break;
        case 49:
            result = 0;
            next = 0xEB;
            break;
        default:
            result = 3;
            break;
        }

        switch (result) {
        case 0:
            Advance(self, next);
            break;
        case 1:
            break;
        case 2:
            self->target = FallbackActor;
            Advance(self, next);
            break;
        }
    } else if (padCopyStatus[2] & 0x800) {
        switch (yCommand) {
        case 39:
            result = 0;
            next = 0x26;
            break;
        case 31:
            target = carried;
            self->targetId.kind = 6;
            self->target = target;
            // fall through
        case 30:
            result = Send(self, target, 0x13);
            next = 0x89;
            break;
        case 6:
            result = Send(self, target, 0xC);
            next = 0x85;
            break;
        case 8:
            result = Send(self, target, 0xD);
            next = 9;
            break;
        case 9:
            result = Send(self, target, 0xE);
            next = 0xAF;
            break;
        case 29: {
            PlayerCommands::Placement pose;
            SetPlacement(self, pose);
            result = Send(self, carried, 0x10, reinterpret_cast<saddr>(&pose));
            next = 0x88;
            break;
        }
        default:
            result = 3;
            break;
        }

        switch (result) {
        case 0:
            Advance(self, next);
            break;
        case 1:
            break;
        case 2:
            self->target = FallbackActor;
            Advance(self, next);
            break;
        }
    }
}
