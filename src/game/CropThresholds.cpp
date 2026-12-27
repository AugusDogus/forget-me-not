#include "dolphin/types.h"

// Stage progress and fertilizer growth use separate factors in thousandths.
s32 cropStageFactorMin = 900;
s32 cropStageFactorMax = 1100;
s32 cropGrowthFactorMin = 900;
s32 cropGrowthFactorMax = 1100;

// Inclusive upper indices for the flags and the fruit slot permutations.
s32 cropFlagSetIndexMax = 9;
s32 cropFlagClearIndexMax = 9;
s32 fruitColumnOrderMax = 6;
s32 fruitRowOrderMax = 6;

s32 fruitDropAngleMax = 359;
s32 fruitDropMinutesMin = 2500;
s32 fruitDropMinutesMax = 4000;

s32 grassHarvestYield = 1;
u32 grassInitialGrowthMax = 573;
