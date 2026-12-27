#include "dolphin/types.h"

// Zero lower bounds share writable small data with the upper bounds.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Inclusive roll bounds. Each resident check reads its own pair at runtime,
// including the repeated ranges and the shared candidate score range.
u32 indoorPreferenceLow = 1;
u32 indoorPreferenceHigh = 100;
u32 locationScoreLow = 1;
u32 locationScoreHigh = 100;
u32 childInterestLow = 50;
u32 childInterestHigh = 100;
u32 childProfileLow = 30;
u32 childProfileHigh = 100;
u32 targetProfileMax = 200;
u32 targetScoreLow = 100;
u32 targetScoreHigh = 200;
u32 targetMoodMax = 100;
u32 nearbyScoreLow = 1;
u32 nearbyScoreHigh = 100;
u32 pathPreferenceMax = 100;
u32 pathScoreLow = 100;
u32 pathScoreHigh = 200;
u32 pathMoodMax = 100;
u32 indoorProfileMax = 200;
u32 indoorScoreLow = 100;
u32 indoorScoreHigh = 200;
u32 indoorMoodMax = 100;
u32 weatherScoreLow = 100;
u32 weatherScoreHigh = 200;

// Paired residents select an action by weight and a duration in minutes.
u32 pairedActionLow = 1;
u32 pairedActionHigh = 100;
u32 pairedLongMin = 5;
u32 pairedLongMax = 15;
u32 pairedShortMin = 2;
u32 pairedShortMax = 8;
u32 pairedMediumMin = 3;
u32 pairedMediumMax = 10;
u32 pairedFallbackMin = 5;
u32 pairedFallbackMax = 10;

// When the action has no explicit stat, location bits select all applicable
// secondary stats. The test order corresponds to action types 1, 2, 5, 3, 4, 6.
u32 childMoodMax = 60;
u32 childStatFlag1 = 116;
u32 childStatFlag2 = 117;
u32 childStatFlag5 = 118;
u32 childStatFlag3 = 119;
u32 childStatFlag4 = 120;
u32 childStatFlag6 = 121;
u32 childAlternateBlockFlag = 115;
u32 childAlternateProfileLow = 0;
u32 childAlternateProfileHigh = 30;
u32 childAlternateLow = 0;
u32 childAlternateHigh = 100;

// Wake-up offsets, energy multipliers and weather-dependent mood.
u32 afterEightSecondsMax = 27;
u32 wakeSecondsMax = 27;
u32 latestWakeSecondsMax = 27;
u32 wakeChanceMax = 80;
u32 initialWakeSecondLow = 3;
u32 initialWakeSecondHigh = 59;
u32 seasonWakeSecondLow = 3;
u32 seasonWakeSecondHigh = 59;
u32 scheduledEnergyLow = 3;
u32 scheduledEnergyHigh = 8;
u32 normalEnergyLow = 5;
u32 normalEnergyHigh = 15;
u32 clearMoodLow = 12;
u32 clearMoodHigh = 16;
u32 wetMoodLow = 6;
u32 wetMoodHigh = 10;
u32 otherMoodLow = 8;
u32 otherMoodHigh = 12;

// Daily schedule filter indices and inclusive selection bounds.
u32 lowMoodMin = 1;
u32 lowMoodMax = 20;
u32 lowMoodFilter = 0;
u32 scheduleTraitLow = 1;
u32 scheduleTraitHigh = 100;
u32 highMoodMin = 50;
u32 highMoodMax = 100;
u32 highMoodFilter = 1;
u32 activeChildLow = 65;
u32 activeChildHigh = 100;
u32 quietChildLow = 40;
u32 quietChildHigh = 60;
u32 firstDailyCandidate = 0;
u32 wakeTransitionLow = 1;
u32 wakeTransitionHigh = 50;
u32 unscheduledMinutesLow = 1;
u32 unscheduledMinutesHigh = 60;
u32 durationFactorLow = 5;
u32 durationFactorHigh = 10;
u32 fallbackMinutesLow = 1;
u32 fallbackMinutesHigh = 10;

// Outdoor locations, other locations, then residents with no current target.
u32 outdoorLocationBit = 1;
u32 outdoorLevelLow = 50000;
u32 outdoorLevelHigh = 80000;
u32 outdoorMoodLow = 50;
u32 outdoorMoodHigh = 100;
u32 outdoorTraitLow = 0;
u32 outdoorTraitHigh = 50;
u32 currentLocationScoreLow = 0;
u32 currentLocationScoreHigh = 100;
u32 currentLocationTraitLow = 0;
u32 currentLocationTraitHigh = 50;
u32 currentLocationMoodLow = 50;
u32 currentLocationMoodHigh = 100;
u32 childIdleTraitMax = 100;
u32 idleTraitMax = 100;
u32 idleLevelMax = 80000;

s32 residentUpdateStep = 1;
s32 residentTransitionStep = 1;

// These are bit indices in a location record, distinct from the rule flags.
u32 scheduleIndoorBit = 0;
u32 scheduleOutdoorBit = 1;
u32 firstScheduleCandidate = 0;
u32 childTargetChanceLow = 0;
u32 childTargetChanceHigh = 100;
u32 childTargetMoodLow = 0;
u32 childTargetMoodHigh = 30;
u32 childTargetProfileLow = 25;
u32 childTargetProfileHigh = 75;
u32 childTargetSmallLossMin = 1;
u32 childTargetSmallLossMax = 3;
u32 childTargetLargeLossMin = 4;
u32 childTargetLargeLossMax = 6;
u32 firstTargetActionCandidate = 0;
