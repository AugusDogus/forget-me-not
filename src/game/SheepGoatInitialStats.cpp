#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Chase checks subtract the threshold from a scaled stat. The stat starts at
// 700 plus a random offset and decays each update.
s32 companionChaseThresholdMin = 0;
s32 companionChaseOffsetMin = -99;
s32 companionChaseOffsetMax = 99;
s32 companionHealthDamageStress = 600;
s32 companionChaseDecay = 2;
s32 companionExhaustionHealthLoss = 1000;
s32 companionBarnFeedLoss = 5;
s32 companionOutsideFeedLoss = 5;
s32 companionIllnessIncrementMin = 1;

s32 companionUnfedDelayMin = 20;
s32 companionUnfedDelayMax = 70;
s32 companionFedDelayMin = 0;
s32 companionFedDelayMax = 40;
s32 companionLongDurationMin = 20;
s32 companionLongDurationMax = 70;
s32 companionShortDurationMin = 0;
