#ifndef GAME_PLAYER_COMMANDS_H
#define GAME_PLAYER_COMMANDS_H

#include "dolphin/types.h"

namespace PlayerCommands {

enum Dimensions { SourceCount = 31, TargetCount = 86 };

enum Target { Mounted = 42, ProductBox = 74, CropBox = 75, RejectedShipment = 76 };

// IDs shared by the player action dispatcher and the on-screen command slots.
enum Command {
    Talk = 1,
    TalkCarried = 3,
    TalkAnimal = 5,
    Show = 11,
    Offer = 14,
    Use = 15,
    Mount = 21,
    Dismount = 22,
    Check = 23,
    InspectItem = 24,
    NorthAction = 25,
    PutDown = 29,
    Pet = 30,
    PetCarried = 31,
    Give = 35,
    Refill = 38,
    Consume = 39,
    Store = 40,
    ShipCrop = 41,
    ShipProduct = 42
};

// Each source (empty hands, carried actor or item class) has one row.
// Both buttons use the same target column. Zero means no command.
struct ActionPair {
    u8 a[TargetCount];
    u8 y[TargetCount];
};

} // namespace PlayerCommands

extern const PlayerCommands::ActionPair playerCommands[PlayerCommands::SourceCount];

#endif
