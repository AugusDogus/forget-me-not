#include "dolphin/types.h"

// Action IDs below 0x40 give a recovery rate. The others index costs from 0x40.
extern const u16 staminaRecoveryRates[] = {
    0, 1000, 1200, 300, 250, 250, 100, 150, 100, 200, 150, 150, 80,
    100, 100, 100, 70, 100, 50, 50, 100, 9000, 30, 30, 10,
};

extern const u16 staminaCosts[] = {
    80, 100, 30, 80, 30, 80, 80, 200, 120, 180, 200, 70,
    150, 70, 150, 120, 70, 250, 100, 120, 150, 100, 70, 70,
    0, 30, 30, 100, 150, 400, 300, 200, 400, 300, 80, 100,
    120, 100, 80, 200, 150, 100, 200, 150, 80, 80, 10,
};
