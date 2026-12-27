#ifndef GAME_ANIMAL_MOTION_DATA_H
#define GAME_ANIMAL_MOTION_DATA_H

#include "dolphin/mtx.h"

namespace AnimalMotion {
struct Save {
    u8 data[0x27E60];
    u8 animals[0x29C78 - 0x27E60];
    Vec positions[65];

    Vec* Position(s32 id) {
        return &positions[id];
    }
};

struct TurnTable {
    u8 values[5];
};

struct DistanceTable {
    u8 values[3];
};

struct Companion {
    u8 data[8];
    s32 id;
    u8 data0C[0x128 - 0xC];
    s32 priority;
};
} // namespace AnimalMotion

extern const AnimalMotion::TurnTable turnWeights;
extern const AnimalMotion::TurnTable turnAngles;
extern const AnimalMotion::DistanceTable distanceWeights;
extern s32 animalTargetIndexMax;
extern s32 animalHeadingMin, animalHeadingMax;
extern s32 animalHeadingRollMin, animalHeadingRollMax;
extern s32 animalTurnMin, animalTurnMax;

#endif
