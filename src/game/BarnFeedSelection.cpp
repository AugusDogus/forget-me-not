#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Select a random stall when the feed request has no valid slot.
u32 feedStallMin = 0;
u32 feedStallMax = 7;
