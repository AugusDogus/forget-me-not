#pragma once

// The two MSL source trees use different headers for the same operations.
// Use the one whose double word access also supports little-endian hosts.
#include "msl/math_private.h"

using uint = unsigned int;
