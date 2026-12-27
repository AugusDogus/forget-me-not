#include "dolphin/types.h"

extern const u8 travelRollLimits[4] = {50, 0, 30, 0};

extern const u8 targetFlag1 = 1 << 0;
extern const u8 targetFlag2 = 1 << 1;
extern const u8 targetFlag3 = 1 << 2;
extern const u8 targetFlag4 = 1 << 3;
extern const u8 roomActionFlag1 = 1 << 0;
extern const u8 roomActionMorePoints = 1 << 1;
extern const u8 roomActionFlag3 = 1 << 2;

extern const u32 targetDistanceLimit = 3;
extern const u32 routePointCapacity = 32;
extern const s8 routeChoices[4] = {1, 2, 3, 4};
extern const u8 changeModeVariants[3] = {10, 9, 0};
extern const s8 actionPointEffects[4] = {12, 5, 0, 0};
extern const s8 actionOptionEffects[4] = {3, 12, 5, 0};
