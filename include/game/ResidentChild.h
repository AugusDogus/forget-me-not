#ifndef GAME_RESIDENT_CHILD_H
#define GAME_RESIDENT_CHILD_H

#include "game/ResidentAction.h"
#include "game/RoomActors.h"

// A conversation can interrupt the wait. Carry the elapsed ticks and original
// motion through the turn so both survive replacement of the secondary action.
struct ChildWaitEntry {
    u8 resume;
    u16 elapsed;
    ResidentPlaybackMode previous;

    void Start(Resident* child, s32 action) const;
};

struct ChildWaitArgs {
    s32 type;
    ChildWaitEntry entry;
};

struct ChildTurnMotion {
    u32 field00;
    Vec target, direction;
    f32 step;
};

struct ChildTurnAction : ResidentAction {
    ChildWaitEntry entry;
    ChildTurnMotion turn;
    bool prompted;
};

struct ChildWaitAction : ResidentAction {
    ChildWaitEntry entry;
    u16 elapsed;
    s32 state;
};

struct ChildWaitExit : ResidentAction {
    ChildWaitEntry entry;
};

// Pickup and placement actions wait for the player's motion to signal them.
struct ChildCarryAction : ResidentAction {
    bool signaled;
};

struct InteractiveChildPickup : ChildCarryAction {
    s32 level;
};

struct HeldChildReaction : ResidentAction {
    s32 option;
    s32 state;
};

struct ChildInteractionDialogue : ResidentAction {
    s32 state;
    ResidentPlaybackMode previous;
};

struct ChildInteractionLine {
    s32 type, message;
    ChildInteractionLine(s32 type, s32 message) : type(type), message(message) {}
};

struct FieldStateEvent;
extern "C" s32 HandleCarriedChildEvent(ResidentAction*, const FieldStateEvent&, bool interactive);

#endif
