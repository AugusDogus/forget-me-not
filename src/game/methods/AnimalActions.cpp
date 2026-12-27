#include "game/AnimalAction.h"

struct MovementTarget {
    s32 id;
    Vec position;
};

extern const AnimalAction horseActions[5] = {
    {27, 0, 0xFFFF, 12},
    {20, 1, 0x011A, 12},
    {5, 0, 0xFFFF, 12},
    {12, 2, 0x0120, 12},
    {6, 0, 0xFFFF, 10},
};

// Companion kinds 25 and 26 share the alternate selection tables.
extern const u8 alternateIdle[9] = {0, 0, 0, 30, 0, 70, 0, 0, 0};
extern const u8 alternateRest[9] = {0, 0, 0, 0, 80, 20, 0, 0, 0};
extern const u8 alternateConditional[3][9] = {
    {0, 30, 0, 0, 0, 0, 25, 15, 30},
    {0, 20, 0, 15, 0, 0, 20, 15, 30},
    {0, 0, 0, 35, 0, 15, 30, 20, 0},
};
extern const u8 alternateMovement[3][9] = {
    {10, 15, 0, 10, 0, 0, 50, 0, 15},
    {30, 10, 0, 20, 0, 0, 15, 10, 15},
    {20, 0, 0, 20, 0, 20, 20, 20, 0},
};
extern const u8 alternateRoaming[2][9] = {
    {20, 10, 0, 10, 0, 0, 50, 0, 10},
    {40, 15, 0, 0, 0, 0, 10, 15, 20},
};

extern const u8 standardIdle[9] = {0, 0, 0, 30, 0, 70, 0, 0, 0};
extern const u8 standardRest[9] = {0, 0, 0, 0, 50, 20, 30, 0, 0};
extern const u8 standardConditional[3][9] = {
    {0, 30, 0, 0, 0, 0, 25, 15, 30},
    {0, 20, 0, 15, 0, 0, 20, 15, 30},
    {0, 0, 0, 35, 0, 15, 30, 20, 0},
};
// The third retail selection reads from offset 18 across the alignment
// gap and into standardRoaming. Keep these two tables adjacent.
extern const u8 standardMovement[2][9] = {
    {30, 10, 0, 20, 0, 0, 15, 10, 15},
    {20, 0, 0, 15, 0, 15, 20, 15, 15},
};
extern const u8 standardRoaming[9] = {40, 15, 0, 0, 0, 0, 10, 15, 20};

extern const s8 companionWeather[8][3] = {
    {-4, 3, 4}, {-3, 2, 3}, {-2, 1, 2}, {-3, 1, 2},
    {-4, 2, 3}, {-5, 3, 4}, {-4, 3, 5}, {-4, 4, 6},
};

extern const AnimalAction alternateActions[10] = {
    {29, 0, 0xFFFF, 12},
    {1, 0, 0x00E3, 3},
    {0, 0, 0x00E3, 3},
    {29, 0, 0xFFFF, 12},
    {29, 0, 0xFFFF, 12},
    {27, 0, 0x00E3, 3},
    {24, 0, 0xFFFF, 10},
    {21, 0, 0x00E3, 12},
    {5, 0, 0xFFFF, 12},
    {21, 2, 0x00E3, 12},
};

extern const AnimalAction standardActions[10] = {
    {29, 0, 0xFFFF, 12},
    {1, 0, 0x0103, 3},
    {0, 0, 0x0103, 3},
    {29, 0, 0xFFFF, 12},
    {29, 0, 0xFFFF, 12},
    {29, 0, 0x0103, 12},
    {24, 0, 0xFFFF, 10},
    {21, 0, 0x0103, 12},
    {5, 0, 0xFFFF, 12},
    {21, 2, 0x0104, 12},
};

extern const MovementTarget defaultTarget = {0, {0.0f, 0.0f, 0.0f}};
