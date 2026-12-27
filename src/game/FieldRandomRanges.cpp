#include "game/AnimalMotionData.h"

// The inclusive random bounds are writable, including their zero lower limits.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 animalTargetIndexMax = 5;
s32 animalHeadingMin = -300;
s32 animalHeadingMax = 300;
s32 animalHeadingRollMin = 1;
s32 animalHeadingRollMax = 99;
s32 animalTurnMin = -300;
s32 animalTurnMax = 300;

s32 deliveryColorRollMin = 0;
s32 deliveryColorRollMax = 9000;
s32 deliveryVariantRollMin = 0;
s32 deliveryVariantRollMax = 10000;
s32 breedingDispositionMin = 0;
s32 breedingDispositionMax = 2;

u32 snowDirectionMax = 7;
u32 snowSwayMax = 7;
s32 scheduleChoiceMin = 0;
s32 scheduleChoiceMax = 2;
s32 scheduleShuffleLast = 2;

u32 weightedChoiceMin = 1;
u32 weightedChoiceMax = 100;
u32 profileChoiceMin = 1;
u32 profileChoiceMax = 100;
s32 windSpeedRollMin = 0;
s32 windSpeedRollMax = 99;
s32 windDirectionRollMin = 0;
s32 windDirectionRollMax = 99;
s32 windTurnRollMin = 0;
s32 windTurnRollMax = 1;
