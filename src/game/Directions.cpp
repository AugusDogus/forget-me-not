#include "game/Directions.h"

// This array was initialized separately in 23 translation units. Each copy
// has its own storage and entry in the global constructor list.
Vec directions[4] = {axisNorth, axisSouth, axisWest, axisEast};
