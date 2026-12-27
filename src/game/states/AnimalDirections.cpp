#include "game/Directions.h"

#ifdef AWL_HOST
Vec directions[4] = {axisNorth, axisSouth, axisWest, axisEast};
#else
// The compiler pooled these constants at the start of the animal data.
struct AnimalConstants {
    s32 values[26];
    Vec unitZ;
    Vec origin;
    Vec up;
    Vec east;
    Vec west;
    Vec north;
    Vec south;
};

extern const AnimalConstants animalConstants;

Vec directions[4] = {animalConstants.north, animalConstants.south, animalConstants.west, animalConstants.east};
#endif
