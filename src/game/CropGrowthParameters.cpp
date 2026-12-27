#include "dolphin/types.h"

// The plot and slot checks draw inclusive thresholds from these ranges.
extern const u16 plotFlag8Minimum = 600;
extern const u16 plotFlag8Maximum = 1200;
extern const u16 plotFlag9Minimum = 600;
extern const u16 plotFlag9Maximum = 1500;
extern const u16 slotType2MinimumAge = 10;
extern const u16 slotType2MaximumAge = 1000;
extern const u16 slotType3MinimumAge = 1400;
extern const u16 slotType3MaximumAge = 2500;
extern const u16 slotType4MinimumAge = 2200;
extern const u16 slotType4MaximumAge = 3500;

extern const s8 earlyTextureByQuality[4] = {0, 2, 4, 0};
extern const s8 lateTextureByQuality[4] = {1, 3, 5, 0};

extern const u8 firstColumnEdge = 1 << 0;
extern const u8 lastColumnEdge = 1 << 1;
extern const u8 firstRowEdge = 1 << 2;
extern const u8 lastRowEdge = 1 << 3;
