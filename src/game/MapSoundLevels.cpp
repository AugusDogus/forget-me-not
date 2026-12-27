#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 mapSoundIndexMin = 0;
s32 mapSoundIndexMax = 2;
u32 specialStreamMin = 0;
u32 specialStreamMax = 1;

f32 daytimeVolume = 1.0f;
f32 silentVolume = 0.0f;
f32 volumeRiseStep = 1.0f / 30.0f;
f32 volumeFallStep = 1.0f / 30.0f;
