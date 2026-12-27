#include "dolphin/types.h"

// Zero lower bounds share the writable small-data section with the other settings.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 cowHealthDamageStress = 600;
s32 missedFeedingHealthLoss = 1500;
s32 missedMilkingHealthLoss = 100;
s32 barnCleanlinessLoss = 5;
s32 outdoorCleanlinessLoss = 5;

s32 dailyRecoveryAffectionScale = 2;
s32 cowIllnessHealthLimit = 3000;
s32 cowIllnessRollMin = 0;
s32 illnessDelayMin = 15;
s32 illnessDelayMax = 50;
s32 fullTreatmentDelayMin = 15;
s32 fullTreatmentDelayMax = 50;
s32 cowTreatmentRollMin = 1;
s32 cowTreatmentRollMax = 100;
s32 treatmentIllnessPenalty = 5;
s32 treatmentAffectionDivisor = 50;
s32 treatmentCountBonus = 20;
s32 recoveryDelayMin = 15;
s32 recoveryDelayMax = 50;
s32 untreatedIllnessLimit = 4;
s32 untreatedSpecialFeedRollMin = 10;
s32 untreatedSpecialFeedRollMax = 80;
s32 untreatedRegularFeedRollMin = 0;
s32 untreatedRegularFeedRollMax = 60;
s32 untreatedAffectionDivisor = 100;
s32 untreatedIllnessScale = 5;

s32 calfFeedingAffection = 10;
s32 cowFeedingAffection = 10;
s32 cowFeedingStressRelief = 300;
s32 cowFeedingStamina = 200;
s32 excessTreatHealthLossMin = 50;
s32 excessTreatHealthLossMax = 150;
s32 treatAffection = 10;
s32 treatStamina = 100;
s32 brushingStressRelief = 100;
s32 washingStressRelief = 100;
s32 cowRepeatTreatmentPenalty = 200;
s32 cowHealthyTreatmentPenalty = 200;

// The milk item is the breed's base item plus the current quality grade.
s32 breed0MilkItemBase = 7;
s32 breed1MilkItemBase = 15;
s32 breed2MilkItemBase = 19;
s32 breed3MilkItemBase = 11;
s32 halfYieldStress = 900;
s32 sixtyPercentYieldStress = 800;
s32 seventyPercentYieldStress = 700;
s32 eightyPercentYieldStress = 600;
s32 ninetyPercentYieldStress = 500;

s32 calfResponseAffection = 700;
s32 cowResponse1Affection = 700;
s32 cowResponse2Affection = 1300;
s32 cowResponse3Affection = 1800;
s32 annoyanceAffectionLoss = 10;
s32 sickAnnoyanceAffectionLoss = 10;
s32 itemReaction1AffectionLoss = 10;
s32 itemReaction3StressGain = 10;

// The second deadline includes a seven-hour offset after the first roll.
s32 unfedDelayRollMin = 1;
s32 unfedDelayRollMax = 10;
s32 unfedDelayMinutesMin = 20;
s32 unfedDelayMinutesMax = 60;
s32 fedDelayRollMin = 1;
s32 fedDelayRollMax = 10;
s32 fedDelayMinutesMin = 1;
s32 fedDelayMinutesMax = 40;
s32 longFollowupRollMin = 1;
s32 longFollowupRollMax = 10;
s32 longFollowupMinutesMin = 20;
s32 longFollowupMinutesMax = 60;
s32 shortFollowupRollMin = 1;
s32 shortFollowupRollMax = 10;
s32 shortFollowupMinutesMin = 1;
s32 shortFollowupMinutesMax = 40;

s32 guaranteedHungerFeedLimit = 19;
s32 threePercentHungerFeedLimit = 69;
s32 twoPercentHungerFeedLimit = 119;
s32 onePercentHungerFeedLimit = 170;
s32 hungerRollMin = 1;
s32 hungerRollMax = 100;
s32 mealStressRelief = 300;
s32 mealStamina = 200;
s32 excessMealTreatHealthLossMin = 50;
s32 excessMealTreatHealthLossMax = 150;
s32 mealTreatStamina = 100;

// Positive and negative actor scores use independent inclusive ranges.
s32 approachAffinity1Min = 0;
s32 approachAffinity1Max = 15;
s32 approachAffinity2Min = 5;
s32 approachAffinity2Max = 25;
s32 approachAffinity3Min = 15;
s32 approachAffinity3Max = 35;
s32 approachAffinity4Min = 25;
s32 approachAffinity4Max = 40;
s32 approachDistance1Min = 0;
s32 approachDistance1Max = 10;
s32 approachDistance2Min = 15;
s32 approachDistance2Max = 25;
s32 approachDistance3Min = 30;
s32 approachDistance3Max = 40;
s32 approachDistance4Min = 35;
s32 approachDistance4Max = 45;

s32 approachTrait1Limit = 10;
s32 approachTrait1Min = 0;
s32 approachTrait1Max = 10;
s32 approachTrait2Limit = 30;
s32 approachTrait2Min = 5;
s32 approachTrait2Max = 20;
s32 approachTrait3Limit = 50;
s32 approachTrait3Min = 10;
s32 approachTrait3Max = 25;
s32 approachTrait4Limit = 80;
s32 approachTrait4Min = 15;
s32 approachTrait4Max = 30;
s32 approachTrait5Min = 20;
s32 approachTrait5Max = 30;

s32 avoidanceAffinity1Min = 0;
s32 avoidanceAffinity1Max = 15;
s32 avoidanceAffinity2Min = 5;
s32 avoidanceAffinity2Max = 25;
s32 avoidanceAffinity3Min = 15;
s32 avoidanceAffinity3Max = 35;
s32 avoidanceAffinity4Min = 25;
s32 avoidanceAffinity4Max = 40;
s32 avoidanceDistance1Min = 0;
s32 avoidanceDistance1Max = 10;
s32 avoidanceDistance2Min = 15;
s32 avoidanceDistance2Max = 25;
s32 avoidanceDistance3Min = 30;
s32 avoidanceDistance3Max = 40;
s32 avoidanceDistance4Min = 35;
s32 avoidanceDistance4Max = 45;

s32 annoyanceAffectionCeiling = 2000;
s32 annoyanceStressWeight = 100;
s32 annoyanceRollMin = 1;
s32 annoyanceRollMax = 100;
s32 annoyanceStressLimit = 500;
s32 highStressAffectionLoss = 10;
s32 annoyanceAffectionLimit = 1200;
s32 highAffectionStressGain = 20;
s32 lowAffectionStressGain = 30;

s32 cowMovementStressLimit = 500;
s32 cowMovementStressRollMin = 1;
s32 cowMovementStressRollMax = 100;
s32 cowMovementStressWeight = 3;
s32 barnMode3RollMin = 1;
s32 barnMode3RollMax = 100;
s32 barnMode2RollMin = 1;
s32 barnMode2RollMax = 100;

f32 milkYieldHealthFactor = 0.6f;
f32 milkQualityHealthFactor = 0.5f;
s32 milkGradeUpTo40 = 0;
s32 milkGradeUpTo80 = 1;
s32 milkGradeUpTo110 = 2;
s32 milkGradeAbove110 = 3;
s32 cowInitialIllness = 1;
s32 cowRecoveredHealth = 7000;
s32 milkingStationRollMin = 1;
s32 milkingStationRollMax = 100;
s32 cowLowCleanlinessLimit = 30;

s32 cowActionDelayMin = 0;
s32 cowActionDelayMax = 2;
s32 interactionTraitWeight = 2;
s32 interactionAffectionWeight = 2;
s32 fullAnnoyanceRollMin = 1;
s32 fullAnnoyanceRollMax = 100;
s32 interactionTimeRollMin = 0;
s32 repeatInteractionTimeRollMin = 0;
s32 brushingTraitWeight = 2;
s32 brushingAffectionWeight = 2;
s32 cowActivityRollMin = 1;
s32 cowActivityStressLimit = 500;
s32 stressedActivityRollMin = 1;
s32 stressedActivityRollMax = 100;
f32 activityStressFactor = 0.4f;

s32 calfSexRollMin = 1;
s32 calfSexRollMax = 100;
s32 calfBreedRollMin = 1;
s32 calfBreedRollMax = 100;
s32 calfGrowthDelayMin = 0;
s32 calfDisposition0TraitMin = 65;
s32 calfDisposition0TraitMax = 100;
s32 calfDisposition1TraitMin = 50;
s32 calfDisposition1TraitMax = 100;
s32 calfDisposition2TraitMin = 50;
s32 calfDisposition2TraitMax = 85;

s32 cowLowStaminaLimit = 300;
s32 unwellMessageStress = 500;
s32 stressMessageLimit = 500;
s32 pregnancyMessageStress = 500;
s32 healthyMessageHealth = 18000;
s32 healthyMessageAffection = 1800;
u32 birthMinuteMin = 376;
u32 birthMinuteMax = 886;
u32 breedingRollMin = 1;
u32 breedingRollMax = 100;
u32 bullIndexMin = 0;
