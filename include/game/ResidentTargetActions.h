#ifndef GAME_RESIDENT_TARGET_ACTIONS_H
#define GAME_RESIDENT_TARGET_ACTIONS_H

#include "dolphin/types.h"

namespace ResidentTargetActions {
struct Rule {
    u8 chapters;
    u8 condition;
    s8 variant;
    u16 firstDuration;
    u16 mode;
    u16 secondDuration;
    s16 group;
};

struct Group {
    u16 set;
    u16 count;
    const u8* weights;
};

struct Actions {
    u8 ruleCount;
    u8 groupCount;
    u8 setCount;
    const Rule* rules;
    const Group* groups;
    const u8* const* sets;
};
} // namespace ResidentTargetActions

extern const ResidentTargetActions::Actions residentTargetActions[34];

#endif
