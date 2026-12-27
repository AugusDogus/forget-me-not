#include "dolphin/types.h"

// Zero is an inclusive lower bound stored alongside each upper bound.
#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

// Action 8 tracks the target duration and interrupt interval independently.
s32 targetElapsedStep = 1;
s32 targetInterruptStep = 1;
u32 targetFinishRollMin = 1;
u32 targetFinishRollMax = 60;
u32 targetInterruptProfileMin = 1;
u32 targetInterruptProfileMax = 200;
u32 targetActiveRollMin = 1;
u32 targetActiveRollMax = 100;

// Action 12 periodically chooses an action from the current schedule entry.
s32 scheduleElapsedStep = 1;
s32 scheduleChoiceStep = 1;
u32 scheduleFinishRollMin = 1;
u32 scheduleFinishRollMax = 60;
u32 scheduleActionRollMin = 1;
u32 scheduleActionRollMax = 200;

u32 residentRouteIndexMin = 0;
u32 residentRouteIndexMax = 3;
u32 childWalkMoodMin = 30;
u32 childWalkMoodMax = 40;
u32 childWalkStatPercentMin = 75;
u32 childWalkStatPercentMax = 100;
u32 childFastProfileMin = 0;
u32 childFastProfileMax = 75;
u32 childSlowProfileMin = 20;
u32 childSlowProfileMax = 30;
u32 childLowMoodProfileMin = 20;
u32 childLowMoodProfileMax = 80;

u32 greetingMessageMin = 0;
u32 greetingMessageMax = 2;
u32 action19ExitRollMin = 0;
u32 action19ExitRollMax = 100;

// Action 21 adds a signed mood offset using the unsigned RandomRange helper.
u32 action21MoodOffsetMin = static_cast<u32>(-10);
u32 action21MoodOffsetMax = 10;

u32 actionEffectRollMin = 0;
u32 actionEffectRollMax = 100;
u32 actionMessageRollMin = 0;
u32 actionMessageRollMax = 100;
u32 actionMessageMoodMin = 15;
u32 actionMessageMoodMax = 25;
u32 actionMessageProfileMin = 65;
u32 actionMessageProfileMax = 75;
u32 actionMessageVariantMin = 0;
u32 actionMessageVariantMax = 1;
u32 responseRollMin = 0;
u32 responseRollMax = 100;
u32 responseProfileMin = 20;
u32 responseProfileMax = 30;
u32 responseVariantMin = 0;
u32 responseVariantMax = 2;

u32 chapterMessageMoodMin = 15;
u32 chapterMessageMoodMax = 25;
u32 chapterMessageVariantMin = 0;
u32 chapterMessageVariantMax = 1;
u32 earlyMessageProfileMin = 65;
u32 earlyMessageProfileMax = 75;
u32 earlyMessageMoodMin = 20;
u32 earlyMessageMoodMax = 35;
u32 lowMessageVariantMin = 0;
u32 lowMessageVariantMax = 1;
u32 conditionMessageVariantMin = 0;
u32 conditionMessageVariantMax = 1;
u32 alternateMessageMetricMin = 50;
u32 alternateMessageMetricMax = 60;
u32 alternateStatPercentMin = 70;
u32 alternateStatPercentMax = 100;
u32 statMessageVariantMin = 0;
u32 statMessageVariantMax = 1;
u32 alternateMessageVariantMin = 0;
u32 alternateMessageVariantMax = 1;
u32 fallbackMessageVariantMin = 0;
u32 fallbackMessageVariantMax = 1;
