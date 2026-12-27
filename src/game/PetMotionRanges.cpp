#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Inclusive bounds for temporary pets and the saved pet's appearance.
s32 petInitialAngleMin = 0;
s32 petInitialAngleMax = 359;
s32 petVariantMin = 0;
s32 petVariantMax = 2;

// Movement adds a random offset to the base step count and heading.
s32 petRetreatFieldStepsMax = 4;
s32 petRetreatRoomStepsMax = 2;
s32 petRetreatAngleMax = 180;
s32 petWalkAngleMax = 180;
s32 petWalkFieldStepsMax = 3;
s32 petWalkRoomStepsMax = 2;
s32 petMotionRollMax = 99;

u32 motionFarmAngleMax = 359;
u32 motionClipRowMin = 0;
u32 motionClipRowMax = 2;
u32 motionInitialDelayMax = 120;
u32 motionInitialIntervalMax = 120;
u32 motionChoiceMin = 0;
u32 motionChoiceMax = 2;
u32 motionResetDelayMax = 120;
u32 motionResetIntervalMax = 120;
u32 motionChapterDelayMax = 120;
u32 motionChapterIntervalMax = 120;

s32 simpleMotionStateRollMax = 99;
u32 simpleMotionRetreatFieldStepsMax = 4;
u32 simpleMotionRetreatRoomStepsMax = 2;
u32 simpleMotionRetreatAngleMax = 180;
u32 simpleMotionRepeatMin = 1;
u32 simpleMotionRepeatMax = 3;
u32 simpleMotionRunFieldStepsMax = 5;
u32 simpleMotionRunRoomStepsMax = 2;
u32 simpleMotionAffinityRollMax = 79;
u32 simpleMotionChoiceRollMax = 99;
u32 simpleMotionBranchRollMax = 1;
u32 simpleMotionFarmAngleMax = 359;
