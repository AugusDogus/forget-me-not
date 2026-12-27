#ifndef GAME_BIRD_ACTIONS_H
#define GAME_BIRD_ACTIONS_H

#include "dolphin/types.h"

namespace BirdActions {
// A command selects a column of the controller's transition table.
enum Command { CommandCount = 14, NoCommand = 15 };
enum Sound { NoSound = 0xFFFF };
typedef u8 CommandWeights[CommandCount];

struct Action {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};
} // namespace BirdActions

#endif
