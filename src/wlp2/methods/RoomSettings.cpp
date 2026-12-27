#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"

extern const Vec hybridStart = {-2.4f, 0.0f, -6.2f};
extern const Vec hybridForward = {0.0f, 0.0f, 1.0f};
extern const Vec hybridMotionOrigin = {0.0f, 0.0f, 0.0f};

extern const GXColor hybridFadeStart = {0, 0, 0, 0};
extern const GXColor hybridFadeEnd = {0, 0, 0, 255};
extern const GXColor hybridResultFadeStart = {0, 0, 0, 0};
extern const GXColor hybridResultFadeEnd = {0, 0, 0, 255};
extern const GXColor facilityFadeBlack = {0, 0, 0, 255};
extern const GXColor facilityFirstFade = {0, 0, 0, 255};
extern const GXColor facilitySecondFade = {0, 0, 0, 255};
extern const GXColor facilityFadeFrom = {0, 0, 0, 255};
extern const GXColor facilityFadeTo = {0, 0, 0, 0};
extern const GXColor televisionFadeInStart = {0, 0, 0, 255};
extern const GXColor televisionFadeInEnd = {0, 0, 0, 0};
extern const GXColor televisionFadeOutStart = {0, 0, 0, 0};
extern const GXColor televisionFadeOutEnd = {0, 0, 0, 255};

extern const Vec roomPropMin = {-1.0f, 0.0f, -1.0f};
extern const Vec roomPropMax = {1.0f, 2.0f, 1.0f};

// The random bounds include both endpoints, and the zeroes live in initialized data.
#ifdef __MWERKS__
#pragma push
#pragma section data_type ".data" ".data"
#endif

s32 digItemMin = 1, digItemMax = 100;
s32 digTabletMin = 1, digTabletMax = 1000;

s32 motionChoiceMin = 0, motionChoiceMax = 99;
s32 motionModeMin = 0, motionModeMax = 99;
s32 motionAxisMin = 0, motionAxisMax = 100;
s32 motionHeightMin = 30, motionHeightMax = 60;
s32 motionXMin = 15, motionXMax = 30;
s32 motionZMin = 15, motionZMax = 30;
s32 swayHeightMin = 0, swayHeightMax = 15;
s32 swayDepthMin = 30, swayDepthMax = 60;
s32 swayDirectionMin = 0, swayDirectionMax = 99;

s32 choiceFirstMin = 0, choiceFirstMax = 100;
s32 choiceSecondMin = 0, choiceSecondMax = 100;
s32 choiceThirdMin = 0, choiceThirdMax = 100;
s32 choiceFourthMin = 0, choiceFourthMax = 100;
s32 choiceGaugeMin = 0, choiceGaugeMax = 10;
s32 choiceReplyMin = 0, choiceReplyMax = 100;
s32 greetingMin = 0, greetingMax = 100000;
s32 replyMin = 0, replyMax = 100000;

s32 secondLossMin = 5, secondLossMax = 15;
s32 firstLossMin = 5, firstLossMax = 15;
s32 gainMin = 5, gainMax = 15;
s32 extraGainMin = 5, extraGainMax = 15;

s32 idleFirstMin = 0, idleFirstMax = 99;
s32 idleSecondMin = 0, idleSecondMax = 99;
u32 firstAnimationMin = 0, firstAnimationMax = 2;
u32 secondAnimationMin = 0, secondAnimationMax = 2;
u32 resultAnimationMin = 0, resultAnimationMax = 2;

f32 hybridRollMultiplier = 1.0f;
f32 hybridRootMultiplier = 1.0f;
f32 hybridPointOffset = 40.0f;
f32 hybridQualityMultiplier = 1.0f;

s32 emptySupplyCount = 0;
s32 televisionRollMin = 0, televisionRollMax = 1000;
u32 roomStateRollMax = 99;

#ifdef __MWERKS__
#pragma pop
#endif
