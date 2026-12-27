#include "dolphin/types.h"

// PlayerStatus stores fullness at 0x14 and mood at 0x20. Each rest path
// adjusts mood toward the midpoint using separate writable bounds and steps.
s32 shortRestFullnessCost = 10800;
s32 shortRestMoodGainMin = 24999;
s32 shortRestMoodGainMax = 49999;
s32 shortRestMoodGain = 6249;
s32 shortRestMoodCeiling = 49999;
s32 shortRestMoodCeilingValue = 49999;
s32 shortRestMoodLossMin = 49999;
s32 shortRestMoodLossMax = 75000;
s32 shortRestMoodLoss = 6249;
s32 shortRestMoodFloor = 49999;
s32 shortRestMoodFloorValue = 49999;

s32 hungerMoodPenalty = 9999;

// Sleep ending at a specified wake time.
s32 timedSleepMoodGainMin = 24999;
s32 timedSleepMoodGainMax = 49999;
s32 timedSleepMoodGain = 12499;
s32 timedSleepMoodCeiling = 49999;
s32 timedSleepMoodCeilingValue = 49999;
s32 timedSleepMoodLossMin = 49999;
s32 timedSleepMoodLossMax = 75000;
s32 timedSleepMoodLoss = 12499;
s32 timedSleepMoodFloor = 49999;
s32 timedSleepMoodFloorValue = 49999;

// Sleep for the duration calculated from the player's current status.
s32 normalSleepMoodGainMin = 24999;
s32 normalSleepMoodGainMax = 49999;
s32 normalSleepMoodGain = 12499;
s32 normalSleepMoodCeiling = 49999;
s32 normalSleepMoodCeilingValue = 49999;
s32 normalSleepMoodLossMin = 49999;
s32 normalSleepMoodLossMax = 75000;
s32 normalSleepMoodLoss = 12499;
s32 normalSleepMoodFloor = 49999;
s32 normalSleepMoodFloorValue = 49999;

// Percent scales for low stamina and hunger checks. Stamina warnings
// clear five percentage points above their respective trigger levels.
s32 staminaCriticalScale = 100;
s32 staminaWarning20Scale = 100;
s32 staminaClear25Scale = 100;
s32 staminaWarning40Scale = 100;
s32 staminaClear45Scale = 100;
s32 staminaBelow30Scale = 100;
s32 fullnessWarningScale = 100;
s32 fullnessCriticalScale = 100;

// Stamina affects fullness loss and the length of sleep.
s32 fullnessLossStaminaLimit = 100000;
s32 fullnessLossStaminaSlope = 400;
s32 sleepStaminaScale = 100;
s32 sleepStaminaLimit = 100000;

// Fullness affects stamina cost, sleep duration and recovery.
s32 costFullnessLimit = 1350000;
s32 costFullnessBase = 1350000;
s32 sleepFullnessScale = 100;
s32 sleepFullnessSlope = 25;
s32 recoveryFullnessSlope = 80;

// Mood factors use separate curves for stamina cost, recovery and sleep.
s32 costLowMoodScale = 100;
s32 costLowMoodSlope = 50;
s32 costHighMoodScale = 100;
s32 costMidMoodSlope = -2;
s32 costHighMoodSlope = 50;
s32 recoveryLowMoodScale = 100;
s32 recoveryHighMoodScale = 100;
s32 recoveryMidMoodSlope = 2;
s32 sleepMidMoodScale = 100;
s32 sleepHighMoodScale = 100;
s32 sleepHighMoodSlope = 100;

s32 itemFullnessLimit = 1350000;
s32 itemLowMoodScale = 100;
s32 itemHighMoodScale = 100;
s32 itemMidMoodSlope = 100;

// Tool group points awarded per use.
s32 hoePoints = 17;
s32 sicklePoints = 7;
s32 wateringCanPoints = 35;
s32 cowMilkerPoints = 39;
s32 goatMilkerPoints = 833;
s32 shearingTool0Points = 625;
s32 shearingTool1Points = 625;
s32 shearingTool2Points = 312;

s32 medicineMoodLimit = 49999;
s32 medicineMoodGain = 49999;
s32 item527MoodGain = 5000;
s32 item528MoodGain = 6000;
s32 item529MoodGain = 7000;
s32 item52AMoodGain = 8000;
s32 item52BMoodGain = 10000;
s32 item52CMoodGain = 10000;

// Expressions use fractional cutoffs. The sleep record uses integer bands.
f32 happyExpressionMin = 74999.25f;
f32 neutralExpressionMin = 24999.75f;
s32 staminaEffectScale = 100;
s32 staminaWarningIconScale = 100;
s32 sleepNeutralMoodMin = 24999;
s32 sleepHighMoodMin = 75000;
