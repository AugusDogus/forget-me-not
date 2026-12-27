#include "game/ResidentTargetActions.h"

using namespace ResidentTargetActions;

// Each resident has a separate rule. Slot 26 permits every variant.
// A negative group index skips the weighted action lookup.
static Rule rules[] = {
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 31
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 33
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 6
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 19
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 28
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 27
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 17
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 21
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 14
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 20
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 13
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 16
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 22
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 12
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 9
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 30
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 5
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 32
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 3
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 4
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 18
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 23
    {0x3F, 0, -1, 600, 225, 75, -1}, // Slot 26
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 8
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 25
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 15
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 10
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 2
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 11
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 7
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 24
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 29
    {0x3F, 0, 0, 700, 110, 100, -1}, // Slot 1
};

const Actions residentTargetActions[34] = {
    {0, 0, 0, NULL, NULL, NULL},
    {1, 0, 0, &rules[32], NULL, NULL},
    {1, 0, 0, &rules[27], NULL, NULL},
    {1, 0, 0, &rules[18], NULL, NULL},
    {1, 0, 0, &rules[19], NULL, NULL},
    {1, 0, 0, &rules[16], NULL, NULL},
    {1, 0, 0, &rules[2], NULL, NULL},
    {1, 0, 0, &rules[29], NULL, NULL},
    {1, 0, 0, &rules[23], NULL, NULL},
    {1, 0, 0, &rules[14], NULL, NULL},
    {1, 0, 0, &rules[26], NULL, NULL},
    {1, 0, 0, &rules[28], NULL, NULL},
    {1, 0, 0, &rules[13], NULL, NULL},
    {1, 0, 0, &rules[10], NULL, NULL},
    {1, 0, 0, &rules[8], NULL, NULL},
    {1, 0, 0, &rules[25], NULL, NULL},
    {1, 0, 0, &rules[11], NULL, NULL},
    {1, 0, 0, &rules[6], NULL, NULL},
    {1, 0, 0, &rules[20], NULL, NULL},
    {1, 0, 0, &rules[3], NULL, NULL},
    {1, 0, 0, &rules[9], NULL, NULL},
    {1, 0, 0, &rules[7], NULL, NULL},
    {1, 0, 0, &rules[12], NULL, NULL},
    {1, 0, 0, &rules[21], NULL, NULL},
    {1, 0, 0, &rules[30], NULL, NULL},
    {1, 0, 0, &rules[24], NULL, NULL},
    {1, 0, 0, &rules[22], NULL, NULL},
    {1, 0, 0, &rules[5], NULL, NULL},
    {1, 0, 0, &rules[4], NULL, NULL},
    {1, 0, 0, &rules[31], NULL, NULL},
    {1, 0, 0, &rules[15], NULL, NULL},
    {1, 0, 0, &rules[0], NULL, NULL},
    {1, 0, 0, &rules[17], NULL, NULL},
    {1, 0, 0, &rules[1], NULL, NULL},
};
