#ifndef GAME_MOTION_SLOT_H
#define GAME_MOTION_SLOT_H

#include "game/ResourceArchive.h"

struct AnimationBank;

struct MotionSlot {
    AnimationBank* motion;
    ResourceArchive archive;
    AnimationBank* extra;
};

#endif
