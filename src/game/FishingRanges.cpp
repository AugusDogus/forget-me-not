#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Angles and intervals add a random offset to ten. Turn rolls choose the direction.
s32 fishInitialIntervalMin = 0;
s32 fishInitialIntervalMax = 5;
s32 fishInitialTurnRollMax = 2;
s32 fishPositiveTurnMin = 0;
s32 fishPositiveTurnMax = 10;
s32 fishNegativeTurnMin = 0;
s32 fishNegativeTurnMax = 10;
s32 fishIntervalMin = 0;
s32 fishIntervalMax = 5;
s32 fishTurnRollMax = 2;

// Both weighted selections include the two endpoints.
s32 fishSpeciesRollMin = 0;
s32 fishSpeciesRollMax = 100;
s32 fishSizeRollMin = 0;
s32 fishSizeRollMax = 100;
