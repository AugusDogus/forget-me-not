#ifndef GAME_RESIDENT_DIRECTIONS_INL
#define GAME_RESIDENT_DIRECTIONS_INL

#include "game/Directions.h"

// These methods share the resident action file's original data pool.
// Only one split owns the four vectors and their static initializer.
static const Vec north = axisNorth;
static const Vec south = axisSouth;
static const Vec west = axisWest;
static const Vec east = axisEast;

#endif
