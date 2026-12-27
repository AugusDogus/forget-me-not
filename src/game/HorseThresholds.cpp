#include "dolphin/types.h"

// Keep zero lower bounds in writable small data alongside their upper bounds.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

u32 horseReverseRollMin = 0;
u32 horseReverseRollMax = 100;
u32 horseTurnRollMin = 0;
u32 horseTurnRollMax = 100;
u32 horseStopTurnRollMin = 0;
u32 horseStopTurnRollMax = 100;

// The regular update and the extra cost for speeds above 1.5 are cumulative.
s32 horseStaminaDrainMin = 1;
s32 horseIllnessCountdownMin = 1;
s32 horseFastStaminaMin = 2;
s32 horseFastStaminaCost = 2;
s32 horseHealthDamageStress = 600;
s32 horseRestCountdownMin = 1;
s32 horseEnergyRecovery = 300;

s32 horseExhaustionHealthLoss = 1500;
s32 horseFeedLoss = 5;
s32 horseIllnessIncrementMin = 1;

// The first delay offsets a two-hour deadline. Delays of at least 30 minutes
// select the longer range for the second, five-hour timer.
s32 horseExhaustedDelayMin = 20;
s32 horseExhaustedDelayMax = 70;
s32 horseNormalDelayMin = 0;
s32 horseNormalDelayMax = 40;
s32 horseLongDurationMin = 20;
s32 horseLongDurationMax = 70;
s32 horseShortDurationMin = 0;
s32 horseShortDurationMax = 40;

s32 horseInitialIllness = 1;
s32 horseRecoveryIllnessMin = 1;
s32 horseRecoveredHealth = 7000;

s32 horseApproachTrainingDivisor = 10;
s32 horseApproachRollMin = 1;
s32 horseApproachRollMax = 100;

// Training selects either a fixed rest range or a scaled upper bound.
s32 horseFirstTrainingLimit = 1000;
s32 horseFirstRestMin = 0;
s32 horseFirstRestMax = 3;
s32 horseSecondTrainingLimit = 3000;
s32 horseSecondRestMin = 0;
s32 horseSecondRestMax = 3;
s32 horseThirdTrainingLimit = 5000;
s32 horseThirdRestDivisor = 1000;
s32 horseThirdRestMin = 1;
s32 horseFinalRestDivisor = 800;
s32 horseFinalRestMin = 5;

// Hand feeding uses different gains and penalties from grazing or eating at a stall.
s32 horseHandFeedAffection = 10;
s32 horseHandFeedStressRelief = 300;
s32 horseHandFeedStamina = 700;
s32 horseHandOverfeedLossMin = 100;
s32 horseHandOverfeedLossMax = 200;
s32 horseLikedFoodAffection = 5;
s32 horseOtherFoodStressRelief = 100;
s32 horseOtherFoodStamina = 200;
s32 horseAutoFeedStressRelief = 300;
s32 horseAutoFeedStamina = 700;
s32 horseAutoOverfeedLossMin = 100;
s32 horseAutoOverfeedLossMax = 200;
s32 horseAutoExtraStamina = 200;

s32 horseActionAffectionScale = 2;
s32 horseActionStressRelief = 100;
s32 horseRefillStressRelief = 100;
s32 horseRepeatTreatmentPenalty = 200;
s32 horseHealthyTreatmentPenalty = 200;
s32 horseInteractionSoundRollMin = 1;
s32 horseInteractionSoundRollMax = 100;
s32 horseLongInteractionMin = 0;
s32 horseShortInteractionMin = 0;

// The two interactions grant 10 and 15 affection respectively. Their
// long and short repeat limits each scale with the current affection.
s32 horseInteraction10LongScale = 2;
s32 horseInteraction10ShortScale = 2;
s32 horseInteraction15LongScale = 2;
s32 horseInteraction15ShortScale = 2;
s32 horseReaction1AffectionMin = 700;
s32 horseReaction2AffectionMin = 1300;
s32 horseReaction3AffectionMin = 1800;
s32 horseRepeatAffectionLoss = 10;
s32 horseSickRepeatAffectionLoss = 10;
s32 horseItemReaction1AffectionLoss = 1;
s32 horseItemReaction3StressGain = 1;

s32 horsePenaltyAffectionBase = 2000;
s32 horsePenaltyStressDivisor = 2000;
s32 horsePenaltyRollMin = 1;
s32 horsePenaltyRollMax = 100;
s32 horsePenaltyStressLimit = 500;
s32 horsePenaltyAffectionLoss = 10;
s32 horsePenaltyAffectionLimit = 1200;
s32 horseHighAffectionStressGain = 20;
s32 horseLowAffectionStressGain = 30;
s32 horseLowFeedLimit = 30;

s32 horseActionDelayMin = 0;
s32 horseActionDelayMax = 2;
s32 horseLowStaminaLimit = 300;

// Each location has two motion tables. Before using a table, the horse
// compares stamina divided by the corresponding divisor with a random roll.
s32 horseBarnStaminaDivisor = 8;
s32 horseBarnRollMin = 1;
s32 horseBarnRollMax = 100;
s32 horseBarnAltStaminaDivisor = 10;
s32 horseBarnAltRollMin = 1;
s32 horseBarnAltRollMax = 100;
s32 horseOtherStaminaDivisor = 8;
s32 horseOtherRollMin = 1;
s32 horseOtherRollMax = 100;
s32 horseOtherAltStaminaDivisor = 10;
s32 horseOtherAltRollMin = 1;
s32 horseOtherAltRollMax = 100;
s32 horseFarmStaminaDivisor = 8;
s32 horseFarmRollMin = 1;
s32 horseFarmRollMax = 100;
s32 horseFarmAltStaminaDivisor = 10;
s32 horseFarmAltRollMin = 1;
s32 horseFarmAltRollMax = 100;

s32 horseIdleStressLimit = 600;
s32 horseMode20StressLimit = 600;
s32 horseExhaustedEnergyLimit = 2000;
s32 horseSeekFeedStaminaLimit = 300;
s32 horseBarnArrivalRollMin = 1;
s32 horseBarnArrivalRollMax = 100;
s32 horseFarmArrivalRollMin = 1;
s32 horseFarmArrivalRollMax = 100;
s32 horseReverseTurnRollMin = 1;
s32 horseReverseTurnRollMax = 100;

s32 horseBaseSpeedEnergyScale = 3;
s32 horseTopSpeedTrainingScale = 65;
f32 horseMotionTrainingFactor = 0.5f;
f32 horseMotionHealthFactor = 0.6f;

s32 horseDialogueStressLimit = 500;
s32 horseDialogueHealthLimit = 18000;
s32 horseDialogueAffectionMin = 1800;
