#pragma once

// <math.h> in the game must not add C++ float overloads to MSL's double API.
#include "../math_game.h"

#define fabs __builtin_fabs
