#include "dolphin/gx/GXStruct.h"

// Transparent endpoints are copied by value into the fade and fog routines.
#ifdef __MWERKS__
#pragma section sdata_type ".sdata" ".sbss2"
#endif

const GXColor actionFadeStart;
const GXColor actionHoldStart;
const GXColor itemFadeStart;
const GXColor itemFadeEnd;
const GXColor viewFadeStart;
const GXColor viewFadeEnd;

const GXColor longFadeStart;
const GXColor actionPointFadeStart;
const GXColor quickFadeStart;
const GXColor quickFadeEnd;
const GXColor placementFadeStart;
const GXColor placementFadeEnd;
const GXColor eventFadeStart;

const GXColor barnFadeEnd;
const GXColor doorFadeStart;
const GXColor rucksackFadeEnd;
const GXColor rucksackFadeStart;
const GXColor mapMenuFadeEnd;
const GXColor mapMenuFadeStart;
const GXColor enterFishingFadeStart;
const GXColor exitFishingFadeStart;

const GXColor disabledFogColor;
const GXColor hsdFogZeroColor;
