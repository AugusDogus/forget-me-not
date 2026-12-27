#ifndef GAME_TARGET_EVENT_H
#define GAME_TARGET_EVENT_H

#include "game/Directions.h"
#include "game/Item.h"
#ifdef AWL_HOST
#include "game/PlayerStatus.h"
#endif

struct TargetEvent {
    s32 sender, kind;
    saddr data;
    s32 item;
    s32 target, type, area, room;
    Vec position;
    f32 radius;

    TargetEvent(s32 to, s32 from, s32 kind, saddr data = 0, ItemId item = NoItem)
        : sender(from), kind(kind), data(data), item(item), target(to), type(-1), area(-1), room(0),
          position(origin), radius(0.0f) {}

    // The main interaction dispatcher calls the out-of-line integer overload.
    TargetEvent(s32 to, s32 from, s32 kind, saddr data, s32 item);
    virtual ~TargetEvent();
};

extern "C" s32 SendActorMessage(TargetEvent*);

// Native code uses the shared PlayerActor, while console command handlers
// each describe only the fields they use.
#ifdef AWL_HOST
#define PLAYER_COMMAND_FIELD(self, member, console) ((self)->member)
#else
#define PLAYER_COMMAND_FIELD(self, member, console) ((self)->console)
#endif

namespace PlayerCommands {
struct ActorInfo {
    u8 data[4];
    s32 id;
    s32 field08;
    s32 room;
};

#ifdef AWL_HOST
typedef PlayerStatus Status;
#else
// Fields of the player status record used when selecting an action.
struct Status {
    u8 data[0x32];
    u8 level;
    u8 data33[0x144 - 0x33];
    s32 item;
    s32 carried;
    u8 data14C[0x170 - 0x14C];
    Vec position;
    u8 horseStateFlag;
};
#endif

struct Placement {
    s32 room;
    Vec position;
    Vec heading;
    u8 reserved[4];
};
} // namespace PlayerCommands

struct PlayerTarget {
    s32 kind;
    s32 index;

    PlayerTarget() {}
    PlayerTarget(s32 kind, s32 index) : kind(kind), index(index) {}

    s32 Kind() const {
        return kind;
    }

    s32 Index() const {
        return index;
    }
};

// The carried-actor constructor is linked with the global ActorId enum.
#ifdef AWL_HOST
enum CarriedActorId : s32 { NoActor = 0, FallbackActor = 0x7B3 };
#else
enum ActorId { NoActor = 0, FallbackActor = 0x7B3 };
typedef ActorId CarriedActorId;
#endif

struct ActionChoices {
    s32 room;
    Vec position;
    Vec facing;
    PlayerTarget id;
    s32 mode;
    s32 item;
    s32 carried;
    u32 aCommand, yCommand, slot2Command;

    // The main dispatcher fills this storage through the constructor entry points.
    ActionChoices() {}
    ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                  s32 kind, s32 index, s32 mode, ItemId item);
    ActionChoices(s32 room, const Vec* position, const Vec* facing, s32 special,
                  s32 kind, s32 index, s32 mode, CarriedActorId carried);
};

struct MapChangePoint;
struct ItemGroups;
extern ItemGroups* gItemGroups;

extern "C" {
u8 FindNearestActorTarget(ItemGroups*, s32* id, s32* type, PlayerTarget* target, Vec* position,
                          Vec* heading, s32* mode, s32 room, u32 mask, const Vec* point,
                          const Vec* direction, f32 angle, f32 minimum, f32 maximum);
s32 FindPlayerDismountPosition(PlayerCommands::Status*);
void ResolvePlayerCommands(ActionChoices*, s32 source, s32 target);
s32 GetItemCommandSource(ActionChoices*);
s32 GetCarriedActorCommandSource(ActionChoices*);
u8 CanCarryActorThroughMapChange(ActionChoices*, const MapChangePoint*);
s32 GetPlayerCommandTarget(ActionChoices*, s32, s32, const Vec*);
s32 GetMountedCommandTarget(ActionChoices*);
}

#endif
