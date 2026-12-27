#ifndef GAME_RESIDENT_MOTION_H
#define GAME_RESIDENT_MOTION_H

#include "dolphin/types.h"

namespace ResidentMotion {

// Each resident has a list of rules. Chapter and location tests select a rule,
// then weights select the next command within that rule's command range.
// With CheckLocations, the location list is an inclusion test unless one
// of the location flags is set. Those rules instead exclude listed locations.
// Spouse bits select the allowed spouse IDs among residents 2, 3 and 4.
enum RuleFlag {
    CheckLocations = 1,
    LocationFlag0 = 2,
    LocationFlag1 = 4,
    CheckCondition = 8,
    Spouse2 = 16,
    Spouse3 = 32,
    Spouse4 = 64
};

struct Rule {
    u16 flags;
    u16 condition;
    u8 chapterMask;
    s8 variant;
    u8 locationCount;
    u8 commandCount;
    u16 firstLocation;
    u16 firstCommand;
};

enum CommandKind { MoveCommand, BranchCommand, TargetCommand };

// Index selects the move, branch or target table indicated by kind.
struct Command {
    u8 kind;
    u16 index;
};

enum Facing { NoTarget, TowardLocation, AwayFromLocation, TowardPoint, AwayFromPoint };
enum { NoVariant = 255, NoGroup = -1 };

// Weight offsets are byte indices. Commands use one weight per command
// in the current rule, while an action group uses one weight per action.
struct Move {
    u8 facing;
    u8 interval;
    u8 variant;
    u8 alternate;
    u16 minDuration;
    u16 maxDuration;
    s16 group;
    u16 weights;
    // A location ID or two signed coordinates in sixteenths, X above Z.
    u32 destination;
};

struct Branch {
    u16 weights;
    u16 alternateWeights;
};

struct Target {
    u8 facing;
    u8 variant;
    u16 weights;
    s32 location;
};

struct ActionGroup {
    u8 count;
    u8 firstAction;
    u16 weights;
};

struct Schedule {
    u32 count;
    const Rule* rules;
    const Command* commands;
    const Move* moves;
    const Branch* branches;
    const Target* targets;
    const ActionGroup* groups;
    const u8* actions;
    const u8* weights;
    const s16* locations;
};

} // namespace ResidentMotion

// Indexed by RoomActors::Slot. Unmapped residents use the empty slot at zero.
extern const ResidentMotion::Schedule residentMotion[34];

#endif
