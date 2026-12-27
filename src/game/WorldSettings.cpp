#include "dolphin/types.h"

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

s32 itemTextureSlotCount = 2;

// Chapter loading and initialization each choose a wildlife actor starting at 44.
u32 loadedWildlifeMaxIndex = 4;
u32 initialWildlifeMaxIndex = 4;
s32 initialFodder = 3;

// Forecast roll and hourly offsets for the two weather changes.
s32 forecastRollMin = 1;
s32 forecastRollMax = 100;
u32 firstChangeHoursMin = 0;
u32 firstChangeHoursMax = 4;
u32 secondChangeHoursMin = 6;
u32 secondChangeHoursMax = 10;

s32 firstHeldItemIndex = 0;
s32 horseSicknessThreshold = 1;

// The Store command adds two to the roll for the message argument.
u32 storageRejectionMin = 0;
u32 storageRejectionMax = 2;
