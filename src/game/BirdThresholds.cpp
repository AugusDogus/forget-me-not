#include "dolphin/types.h"

// The zero lower bounds are stored next to the upper bounds in writable small data.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 healthDamageStress = 7000;
s32 stressRecovery = 30;
s32 shortDelayMin = 0;
s32 shortDelayMax = 40;
s32 longDelayMin = 0;
s32 longDelayMax = 40;

s32 fertileEggRollMin = 1;
s32 fertileEggRollMax = 100;
s32 eggQualityAffection = 9000;
s32 eggQualityRollMin = 0;
s32 eggQualityRollMax = 30;
s32 motionStress = 7000;
s32 missedInteractionPenalty = 70;

s32 illnessHealthLimit = 3000;
s32 initialIllness = 1;
s32 treatmentRollMin = 1;
s32 treatmentRollMax = 100;
s32 treatedHealth = 7000;
s32 minutesPerEgg = 50;
s32 eggDelayMin = 1;
s32 eggDelayMax = 20;
s32 illnessRollMin = 0;
s32 illnessRollMax = 30;
s32 illnessHealthDivisor = 100;
s32 gradeRollMin = 0;
s32 gradeRollMax = 20;
s32 repeatTreatmentPenalty = 100;
s32 healthyTreatmentPenalty = 100;

s32 interactionAffection = 250;
s32 interactionAffectionLimit = 5000;
s32 action5AffectionLoss = 50;
s32 action6ChickAffectionLoss = 50;
s32 action6StressGain = 100;
s32 feedingAffection = 100;
s32 birdDelayMin = 0;
s32 birdDelayMax = 2;

// Each movement decision rolls against its own inclusive range.
s32 chickenCoopRollMin = 1;
s32 chickenCoopRollMax = 100;
s32 chickenCoopTurnMin = 1;
s32 chickenCoopTurnMax = 100;
s32 duckCoopRollMin = 1;
s32 duckCoopRollMax = 100;
s32 duckCoopTurnMin = 1;
s32 duckCoopTurnMax = 100;
s32 duckMode10RollMin = 1;
s32 duckMode10RollMax = 100;
s32 duckMode9RollMin = 1;
s32 duckMode9RollMax = 100;
s32 ducklingMode9RollMin = 1;
s32 ducklingMode9RollMax = 100;

s32 hatchVariantRollMin = 1;
s32 hatchVariantRollMax = 100;
s32 hatchGradeRollMin = 1;
s32 hatchGradeRollMax = 100;
s32 hatchSexRollMin = 1;
s32 hatchSexRollMax = 100;
