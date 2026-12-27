#include "dolphin/types.h"

// Keep zero lower bounds beside the other writable roll limits.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 companionShortDurationMax = 40;

// Illness onset and recovery use separate countdowns.
s32 illnessOnsetHealthLimit = 3000;
s32 illnessOnsetRollMin = 0;
s32 illnessOnsetRollMax = 80;
s32 illnessDelayMin = 15;
s32 illnessDelayMax = 50;
s32 recoveryDelayMin = 15;
s32 recoveryDelayMax = 50;
s32 untreatedAlertIllness = 4;
s32 recoveryIllnessPenalty = 5;
s32 recoveryAffectionDivisor = 50;
s32 recoveryTreatmentBonus = 20;
s32 recoveryRollMin = 1;
s32 recoveryRollMax = 100;
s32 untreatedAlertRollMin = 30;
s32 untreatedAlertRollMax = 60;
s32 untreatedAlertAffectionDivisor = 100;
s32 untreatedAlertIllnessWeight = 10;
s32 initialIllnessLevel = 1;
s32 recoveredHealth = 7000;

s32 premiumGoatMilkAffection = 1800;

// Hand feeding and eating at a stall use separate feed and treat amounts.
s32 handFodderAffection = 10;
s32 handFodderStressRelief = 300;
s32 handFodderFeed = 650;
s32 likedFoodAffection = 10;
s32 handTreatHealthLossMin = 50;
s32 handTreatHealthLossMax = 150;
s32 handFoodFeed = 100;
s32 handFoodStressRelief = 100;
s32 stallFodderStressRelief = 300;
s32 stallFodderFeed = 650;
s32 stallTreatHealthLossMin = 100;
s32 stallTreatHealthLossMax = 200;
s32 stallTreatFeed = 200;

s32 brushDelayAffectionWeight = 2;
s32 brushStressRelief = 100;
s32 washStressRelief = 100;
s32 repeatTreatmentHealthLoss = 200;
s32 healthyTreatmentHealthLoss = 200;

// Repeated interactions have separate long and short delays.
s32 annoyanceRollMin = 1;
s32 annoyanceRollMax = 100;
s32 longInteractionDelayMin = 0;
s32 shortInteractionDelayMin = 0;
s32 talkLongDelayAffectionWeight = 2;
s32 talkShortDelayAffectionWeight = 2;
s32 petLongDelayAffectionWeight = 2;
s32 petShortDelayAffectionWeight = 2;
s32 reactionAffectionTier1 = 700;
s32 reactionAffectionTier2 = 1300;
s32 reactionAffectionTier3 = 1800;
s32 annoyedAffectionLoss = 10;
s32 sickAnnoyedAffectionLoss = 10;

s32 goatHungryFollowLimit = 300;
s32 goatFollowRollMin = 1;
s32 goatFollowRollMax = 100;
s32 sheepFollowPlayerAffection = 600;
s32 sheepFollowPlayerFeedLimit = 300;

s32 annoyanceAffectionLimit = 2000;
s32 annoyanceStressWeight = 100;
s32 annoyancePenaltyRollMin = 1;
s32 annoyancePenaltyRollMax = 100;
s32 highStressLimit = 500;
s32 highStressAffectionLoss = 10;
s32 highAffectionLimit = 1200;
s32 highAffectionStressGain = 20;
s32 lowAffectionStressGain = 30;

// Affection, stress and cleanliness adjust the score that sets the wool grade.
s32 woolVeryLowAffection = 400;
s32 woolVeryLowAffectionPenalty = 10;
s32 woolLowAffection = 700;
s32 woolLowAffectionPenalty = 5;
s32 woolMediumAffection = 1000;
s32 woolHighAffection = 1300;
s32 woolMediumAffectionBonus = 5;
s32 woolVeryHighAffection = 1700;
s32 woolHighAffectionBonus = 10;
s32 woolVeryHighAffectionBonus = 15;
s32 woolLowStress = 400;
s32 woolLowStressBonus = 10;
s32 woolHighStress = 800;
s32 woolHighStressPenalty = 10;
s32 woolLowCleanliness = 40;
s32 woolLowCleanlinessPenalty = 10;
s32 woolHighCleanliness = 80;
s32 woolHighCleanlinessBonus = 10;
s32 woolVeryLowScore = 20;
s32 woolVeryLowGradeLoss = 2;
s32 woolLowScore = 40;
s32 woolLowGradeLoss = 1;
s32 woolHighScore = 70;
s32 woolHighGradeGain = 1;

s32 chaseDriveOffsetMin = -99;
s32 chaseDriveOffsetMax = 99;
s32 chaseRollMin = 1;
s32 chaseRollMax = 100;
s32 chaseDriveDivisor = 10;
s32 chaseBonusMin = 0;
s32 chaseBonusMax = 30;
s32 chaseDriveGain = 50;

s32 dirtyCoatLimit = 30;
s32 mediumWoolGrade = 4;
s32 highWoolGrade = 8;
s32 seekFeedLimit = 300;

s32 motionDelayOffsetMin = 0;
s32 motionDelayOffsetMax = 2;

// Each motion table row has its own chance to skip the action based on feed.
s32 goatRow0FeedDivisor = 6;
s32 goatRow0SkipMin = 1;
s32 goatRow0SkipMax = 100;
s32 goatRow1FeedDivisor = 8;
s32 goatRow1SkipMin = 1;
s32 goatRow1SkipMax = 100;
s32 goatRow2FeedDivisor = 8;
s32 goatRow2SkipMin = 1;
s32 goatRow2SkipMax = 100;

s32 sheepRow0FeedDivisor = 6;
s32 sheepRow0SkipMin = 1;
s32 sheepRow0SkipMax = 100;
s32 sheepRow1FeedDivisor = 8;
s32 sheepRow1SkipMin = 1;
s32 sheepRow1SkipMax = 100;
s32 sheepRow2FeedDivisor = 8;
s32 sheepRow2SkipMin = 1;
s32 sheepRow2SkipMax = 100;

s32 dialogueStressLimit = 500;
s32 selectedAnimalDialogueStress = 500;
s32 dialogueHealthLimit = 18000;
s32 dialogueAffectionLimit = 1800;

s32 handFeedingLimit = 600;
