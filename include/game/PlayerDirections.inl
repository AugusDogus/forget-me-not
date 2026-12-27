#ifndef GAME_PLAYER_DIRECTIONS_INL
#define GAME_PLAYER_DIRECTIONS_INL

#include "game/Directions.h"

// Each player state file initializes its own four vectors. MWCC pools them
// with the command tables and virtual tables in that translation unit.
static Vec directionNorth = axisNorth;
static Vec directionSouth = axisSouth;
static Vec directionWest = axisWest;
static Vec directionEast = axisEast;

#endif
