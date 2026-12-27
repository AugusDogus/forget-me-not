#include "game/ResidentMotion.h"

using namespace ResidentMotion;

// The original tables occupy writable storage. The directory exposes them
// read-only. Short action, weight and location arrays include zero padding
// to the next word, outside the ranges selected by rules and groups.
// Keep both signed fixed-point coordinates legible in constant initializers.
#define POINT_XZ(x, z) ((static_cast<u32>(x) << 16) | static_cast<u16>(z))

// Slot 1, resident 1
static Rule rules01[150] = {
    // 0
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 3, 66, 0},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 5, 66, 3},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 3, 67, 8},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 3, 67, 11},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 3, 69, 14},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 11, 69, 17},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 3, 68, 28},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 5, 68, 31},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 3, 26, 36},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 5, 26, 39},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 4, 65, 44},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 5, 59, 48},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 11, 0x04, 1, 1, 5, 59, 53},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 11, 0x38, 2, 1, 7, 59, 58},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x04, 1, 1, 6, 59, 65},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x38, 2, 1, 7, 59, 71},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 3, 59, 78},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 3, 59, 81},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 10, 0x04, 1, 1, 2, 61, 84},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 10, 0x38, 2, 1, 2, 61, 86},
    // 20
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x04, 1, 1, 6, 64, 88},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x38, 2, 1, 7, 64, 94},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 1, 63, 101},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 1, 63, 102},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x02, 0, 1, 2, 62, 103},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 1, 62, 105},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 1, 62, 106},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 9, 0, 107},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 9, 0, 116},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 2, 0x04, 1, 1, 6, 0, 125},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 2, 0x38, 2, 1, 6, 0, 131},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 10, 0, 137},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 9, 0, 147},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 1, 75, 156},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 1, 75, 157},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 4, 74, 158},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 6, 74, 162},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 3, 76, 168},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 3, 76, 171},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 3, 78, 174},
    // 40
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 3, 78, 177},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 7, 77, 180},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 7, 77, 187},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 8, 77, 194},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 3, 73, 202},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 5, 73, 205},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 4, 72, 210},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 4, 72, 214},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 9, 71, 218},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 9, 71, 227},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 17, 71, 236},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 12, 71, 253},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 12, 71, 265},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 8, 70, 277},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 8, 70, 285},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 14, 70, 293},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 12, 70, 307},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 12, 70, 319},
    {CheckLocations | LocationFlag0 | Spouse4, 0, 0x02, 0, 5, 5, 33, 331},
    {CheckLocations | LocationFlag0 | LocationFlag1 | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 26, 3, 0, 336},
    // 60
    {CheckLocations | LocationFlag0 | LocationFlag1 | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 26, 3, 0, 339},
    {CheckLocations | LocationFlag0 | LocationFlag1 | Spouse4, 0, 0x04, 1, 26, 3, 0, 342},
    {CheckLocations | LocationFlag0 | LocationFlag1 | Spouse2 | Spouse3, 0, 0x04, 1, 26, 3, 0, 345},
    {CheckLocations | LocationFlag0 | Spouse2 | Spouse3, 0, 0x02, 0, 5, 5, 33, 348},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 3, 60, 353},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 3, 0x02, 0, 1, 10, 60, 356},
    {CheckLocations | CheckCondition | Spouse4, 2, 0x02, 0, 1, 3, 60, 366},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3, 2, 0x02, 0, 1, 10, 60, 356},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 6, 60, 369},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 5, 60, 375},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 6, 60, 380},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 5, 60, 386},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 4, 52, 391},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 4, 52, 395},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 4, 52, 399},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 4, 52, 403},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 4, 52, 407},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 7, 33, 411},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 6, 33, 418},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 8, 33, 424},
    // 80
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 11, 0x02, 0, 1, 7, 33, 432},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 3, 0x02, 0, 1, 11, 33, 439},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 2, 0x02, 0, 1, 9, 33, 450},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 14, 0x02, 0, 1, 7, 33, 459},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 12, 0x02, 0, 1, 8, 33, 466},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 15, 0x02, 0, 1, 8, 33, 474},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 13, 0x02, 0, 1, 8, 33, 482},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 7, 33, 490},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 7, 33, 497},
    {CheckLocations | CheckCondition | Spouse4, 5, 0x02, 0, 1, 7, 33, 504},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3, 5, 0x02, 0, 1, 7, 33, 511},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 4, 0x02, 0, 1, 11, 33, 518},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x04, 1, 1, 4, 48, 529},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x38, 2, 1, 6, 48, 533},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 3, 48, 539},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 3, 48, 542},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 10, 45, 545},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 10, 45, 555},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 12, 45, 565},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 12, 45, 577},
    // 100
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 2, 46, 589},
    {CheckLocations | CheckCondition | Spouse4, 2, 0x02, 0, 1, 3, 46, 591},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3, 2, 0x02, 0, 1, 3, 46, 594},
    {CheckLocations | Spouse4, 0, 0x02, 0, 1, 3, 46, 597},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 4, 46, 600},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 3, 46, 604},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 4, 46, 607},
    {CheckLocations | CheckCondition | Spouse4, 5, 0x02, 0, 1, 5, 46, 611},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3, 5, 0x02, 0, 1, 5, 46, 616},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 1, 12, 45, 621},
    {CheckLocations | LocationFlag1 | Spouse4, 0, 0x02, 0, 4, 3, 38, 633},
    {CheckLocations | LocationFlag1 | Spouse2 | Spouse3, 0, 0x02, 0, 4, 3, 38, 636},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 10, 0x04, 1, 7, 3, 26, 639},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 10, 0x04, 1, 7, 3, 26, 642},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 3, 3, 42, 645},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 3, 2, 42, 648},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 3, 5, 42, 650},
    {CheckLocations | Spouse4, 0, 0x02, 0, 2, 3, 38, 655},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x02, 0, 2, 3, 38, 658},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x02, 0, 1, 1, 55, 661},
    // 120
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 1, 55, 662},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 3, 55, 663},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 8, 0x02, 0, 1, 3, 55, 666},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 16, 0x04, 1, 1, 4, 56, 669},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 16, 0x08, 2, 1, 4, 56, 673},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 16, 0x30, 2, 1, 4, 56, 677},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 17, 0x04, 1, 1, 4, 56, 681},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 17, 0x08, 2, 1, 4, 56, 685},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 17, 0x30, 2, 1, 4, 56, 689},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 5, 58, 693},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 5, 58, 698},
    {CheckLocations | Spouse4, 0, 0x04, 1, 1, 5, 58, 703},
    {CheckLocations | Spouse2 | Spouse3, 0, 0x04, 1, 1, 5, 58, 708},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 2, 57, 713},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 4, 57, 715},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 5, 54, 719},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 5, 54, 724},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 5, 54, 729},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 5, 54, 734},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 6, 53, 739},
    // 140
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x08, 2, 1, 6, 53, 745},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x30, 2, 1, 9, 53, 751},
    {CheckLocations | CheckCondition | Spouse4, 6, 0x02, 0, 1, 7, 53, 760},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3, 6, 0x02, 0, 1, 7, 53, 767},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x02, 0, 1, 2, 51, 774},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x04, 1, 1, 7, 50, 776},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x38, 2, 1, 7, 50, 783},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x04, 1, 1, 8, 49, 790},
    {CheckLocations | CheckCondition | Spouse2 | Spouse3 | Spouse4, 9, 0x38, 2, 1, 8, 49, 798},
    {CheckLocations | Spouse2 | Spouse3 | Spouse4, 0, 0x02, 0, 1, 2, 47, 806},
};

static Command commands01[808] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {MoveCommand, 3}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 5},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 6}, {TargetCommand, 0},
    // 16
    {BranchCommand, 0}, {MoveCommand, 7}, {MoveCommand, 8}, {MoveCommand, 9},
    {MoveCommand, 10}, {MoveCommand, 11}, {MoveCommand, 12}, {MoveCommand, 13},
    {MoveCommand, 14}, {MoveCommand, 15}, {TargetCommand, 2}, {BranchCommand, 2},
    {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 17},
    // 32
    {MoveCommand, 2}, {MoveCommand, 18}, {TargetCommand, 3}, {BranchCommand, 3},
    {MoveCommand, 19}, {TargetCommand, 4}, {BranchCommand, 4}, {MoveCommand, 20},
    {MoveCommand, 21}, {MoveCommand, 22}, {TargetCommand, 3}, {BranchCommand, 1},
    {MoveCommand, 23}, {MoveCommand, 24}, {TargetCommand, 5}, {BranchCommand, 5},
    // 48
    {MoveCommand, 25}, {MoveCommand, 26}, {MoveCommand, 27}, {TargetCommand, 6},
    {BranchCommand, 6}, {MoveCommand, 28}, {MoveCommand, 29}, {MoveCommand, 30},
    {TargetCommand, 7}, {BranchCommand, 6}, {MoveCommand, 31}, {MoveCommand, 32},
    {MoveCommand, 33}, {MoveCommand, 34}, {MoveCommand, 35}, {TargetCommand, 8},
    // 64
    {BranchCommand, 7}, {MoveCommand, 36}, {MoveCommand, 37}, {MoveCommand, 38},
    {TargetCommand, 9}, {TargetCommand, 10}, {BranchCommand, 8}, {MoveCommand, 39},
    {MoveCommand, 40}, {MoveCommand, 41}, {MoveCommand, 42}, {MoveCommand, 43},
    {TargetCommand, 11}, {BranchCommand, 9}, {MoveCommand, 44}, {TargetCommand, 12},
    // 80
    {BranchCommand, 10}, {MoveCommand, 45}, {TargetCommand, 0}, {BranchCommand, 11},
    {MoveCommand, 46}, {BranchCommand, 12}, {MoveCommand, 47}, {BranchCommand, 12},
    {MoveCommand, 48}, {MoveCommand, 49}, {MoveCommand, 50}, {MoveCommand, 51},
    {TargetCommand, 13}, {BranchCommand, 13}, {MoveCommand, 52}, {MoveCommand, 53},
    // 96
    {MoveCommand, 54}, {MoveCommand, 55}, {MoveCommand, 56}, {TargetCommand, 14},
    {BranchCommand, 14}, {MoveCommand, 57}, {MoveCommand, 58}, {MoveCommand, 59},
    {MoveCommand, 60}, {MoveCommand, 61}, {MoveCommand, 62}, {MoveCommand, 63},
    {MoveCommand, 64}, {MoveCommand, 65}, {MoveCommand, 66}, {MoveCommand, 67},
    // 112
    {TargetCommand, 15}, {TargetCommand, 16}, {TargetCommand, 17}, {MoveCommand, 68},
    {MoveCommand, 69}, {MoveCommand, 64}, {MoveCommand, 70}, {MoveCommand, 71},
    {MoveCommand, 72}, {TargetCommand, 15}, {TargetCommand, 16}, {TargetCommand, 17},
    {MoveCommand, 68}, {MoveCommand, 73}, {MoveCommand, 74}, {MoveCommand, 75},
    // 128
    {MoveCommand, 76}, {MoveCommand, 77}, {TargetCommand, 18}, {MoveCommand, 78},
    {MoveCommand, 79}, {MoveCommand, 80}, {MoveCommand, 81}, {MoveCommand, 82},
    {TargetCommand, 19}, {MoveCommand, 83}, {MoveCommand, 84}, {MoveCommand, 85},
    {MoveCommand, 86}, {MoveCommand, 87}, {MoveCommand, 88}, {TargetCommand, 20},
    // 144
    {TargetCommand, 21}, {TargetCommand, 22}, {MoveCommand, 89}, {MoveCommand, 90},
    {MoveCommand, 91}, {MoveCommand, 92}, {MoveCommand, 93}, {MoveCommand, 94},
    {TargetCommand, 15}, {TargetCommand, 23}, {TargetCommand, 17}, {MoveCommand, 95},
    {MoveCommand, 96}, {MoveCommand, 97}, {MoveCommand, 98}, {MoveCommand, 99},
    // 160
    {TargetCommand, 24}, {BranchCommand, 15}, {MoveCommand, 100}, {MoveCommand, 101},
    {MoveCommand, 102}, {MoveCommand, 103}, {TargetCommand, 25}, {BranchCommand, 16},
    {MoveCommand, 104}, {MoveCommand, 105}, {MoveCommand, 106}, {MoveCommand, 107},
    {MoveCommand, 108}, {MoveCommand, 109}, {MoveCommand, 104}, {MoveCommand, 110},
    // 176
    {MoveCommand, 111}, {MoveCommand, 107}, {MoveCommand, 112}, {MoveCommand, 113},
    {MoveCommand, 114}, {TargetCommand, 26}, {TargetCommand, 27}, {TargetCommand, 28},
    {MoveCommand, 115}, {MoveCommand, 116}, {BranchCommand, 17}, {MoveCommand, 117},
    {TargetCommand, 26}, {TargetCommand, 29}, {TargetCommand, 30}, {MoveCommand, 118},
    // 192
    {MoveCommand, 119}, {BranchCommand, 17}, {MoveCommand, 120}, {TargetCommand, 31},
    {TargetCommand, 32}, {TargetCommand, 33}, {MoveCommand, 121}, {MoveCommand, 122},
    {MoveCommand, 123}, {BranchCommand, 18}, {MoveCommand, 124}, {TargetCommand, 34},
    {BranchCommand, 19}, {MoveCommand, 125}, {MoveCommand, 126}, {MoveCommand, 127},
    // 208
    {TargetCommand, 35}, {BranchCommand, 20}, {MoveCommand, 128}, {TargetCommand, 36},
    {BranchCommand, 21}, {MoveCommand, 129}, {MoveCommand, 128}, {TargetCommand, 36},
    {BranchCommand, 21}, {MoveCommand, 130}, {MoveCommand, 131}, {TargetCommand, 37},
    {TargetCommand, 38}, {TargetCommand, 39}, {TargetCommand, 40}, {TargetCommand, 41},
    // 224
    {TargetCommand, 42}, {MoveCommand, 132}, {BranchCommand, 22}, {MoveCommand, 133},
    {TargetCommand, 37}, {TargetCommand, 43}, {TargetCommand, 44}, {TargetCommand, 45},
    {TargetCommand, 46}, {TargetCommand, 47}, {MoveCommand, 134}, {BranchCommand, 23},
    {MoveCommand, 135}, {MoveCommand, 136}, {MoveCommand, 137}, {MoveCommand, 138},
    // 240
    {MoveCommand, 139}, {MoveCommand, 140}, {MoveCommand, 141}, {MoveCommand, 142},
    {MoveCommand, 143}, {TargetCommand, 48}, {TargetCommand, 49}, {TargetCommand, 50},
    {TargetCommand, 51}, {TargetCommand, 52}, {TargetCommand, 53}, {MoveCommand, 144},
    {BranchCommand, 24}, {MoveCommand, 145}, {TargetCommand, 54}, {TargetCommand, 55},
    // 256
    {TargetCommand, 56}, {TargetCommand, 57}, {TargetCommand, 58}, {TargetCommand, 59},
    {TargetCommand, 60}, {TargetCommand, 61}, {BranchCommand, 25}, {MoveCommand, 146},
    {MoveCommand, 147}, {MoveCommand, 148}, {TargetCommand, 62}, {TargetCommand, 63},
    {TargetCommand, 64}, {TargetCommand, 65}, {TargetCommand, 66}, {TargetCommand, 67},
    // 272
    {TargetCommand, 60}, {TargetCommand, 61}, {BranchCommand, 25}, {MoveCommand, 149},
    {MoveCommand, 147}, {MoveCommand, 150}, {TargetCommand, 68}, {TargetCommand, 69},
    {TargetCommand, 70}, {TargetCommand, 71}, {TargetCommand, 72}, {MoveCommand, 151},
    {BranchCommand, 26}, {MoveCommand, 152}, {TargetCommand, 73}, {TargetCommand, 74},
    // 288
    {TargetCommand, 75}, {TargetCommand, 76}, {TargetCommand, 77}, {MoveCommand, 153},
    {BranchCommand, 26}, {MoveCommand, 154}, {MoveCommand, 155}, {MoveCommand, 156},
    {MoveCommand, 157}, {MoveCommand, 158}, {MoveCommand, 159}, {MoveCommand, 160},
    {TargetCommand, 78}, {TargetCommand, 79}, {TargetCommand, 80}, {TargetCommand, 81},
    // 304
    {TargetCommand, 82}, {MoveCommand, 161}, {BranchCommand, 27}, {MoveCommand, 162},
    {TargetCommand, 83}, {TargetCommand, 84}, {TargetCommand, 85}, {TargetCommand, 86},
    {TargetCommand, 87}, {TargetCommand, 88}, {TargetCommand, 89}, {BranchCommand, 28},
    {MoveCommand, 163}, {MoveCommand, 164}, {MoveCommand, 165}, {MoveCommand, 166},
    // 320
    {TargetCommand, 90}, {TargetCommand, 91}, {TargetCommand, 92}, {TargetCommand, 93},
    {TargetCommand, 94}, {TargetCommand, 95}, {TargetCommand, 96}, {BranchCommand, 28},
    {MoveCommand, 167}, {MoveCommand, 164}, {MoveCommand, 165}, {MoveCommand, 168},
    {TargetCommand, 97}, {TargetCommand, 98}, {TargetCommand, 99}, {BranchCommand, 29},
    // 336
    {MoveCommand, 169}, {TargetCommand, 34}, {BranchCommand, 0}, {MoveCommand, 170},
    {TargetCommand, 34}, {BranchCommand, 0}, {MoveCommand, 171}, {TargetCommand, 100},
    {BranchCommand, 30}, {MoveCommand, 172}, {TargetCommand, 101}, {BranchCommand, 31},
    {MoveCommand, 173}, {TargetCommand, 102}, {TargetCommand, 103}, {TargetCommand, 104},
    // 352
    {BranchCommand, 32}, {MoveCommand, 174}, {TargetCommand, 34}, {BranchCommand, 33},
    {MoveCommand, 175}, {TargetCommand, 105}, {TargetCommand, 106}, {TargetCommand, 107},
    {TargetCommand, 108}, {TargetCommand, 109}, {BranchCommand, 34}, {MoveCommand, 176},
    {MoveCommand, 177}, {MoveCommand, 178}, {MoveCommand, 179}, {TargetCommand, 110},
    // 368
    {BranchCommand, 35}, {MoveCommand, 180}, {TargetCommand, 111}, {BranchCommand, 36},
    {TargetCommand, 112}, {MoveCommand, 181}, {MoveCommand, 182}, {MoveCommand, 183},
    {TargetCommand, 113}, {TargetCommand, 114}, {TargetCommand, 115}, {BranchCommand, 37},
    {MoveCommand, 184}, {TargetCommand, 116}, {BranchCommand, 36}, {TargetCommand, 117},
    // 384
    {MoveCommand, 181}, {MoveCommand, 185}, {MoveCommand, 186}, {TargetCommand, 118},
    {TargetCommand, 119}, {TargetCommand, 120}, {BranchCommand, 38}, {MoveCommand, 187},
    {MoveCommand, 188}, {MoveCommand, 189}, {BranchCommand, 39}, {MoveCommand, 190},
    {MoveCommand, 191}, {MoveCommand, 192}, {BranchCommand, 40}, {MoveCommand, 193},
    // 400
    {MoveCommand, 194}, {MoveCommand, 195}, {BranchCommand, 41}, {MoveCommand, 196},
    {MoveCommand, 197}, {MoveCommand, 198}, {BranchCommand, 42}, {MoveCommand, 190},
    {MoveCommand, 199}, {MoveCommand, 192}, {BranchCommand, 39}, {MoveCommand, 200},
    {MoveCommand, 201}, {MoveCommand, 202}, {TargetCommand, 121}, {TargetCommand, 122},
    // 416
    {TargetCommand, 123}, {MoveCommand, 203}, {MoveCommand, 204}, {MoveCommand, 205},
    {MoveCommand, 206}, {TargetCommand, 124}, {TargetCommand, 125}, {TargetCommand, 126},
    {MoveCommand, 207}, {MoveCommand, 208}, {MoveCommand, 206}, {TargetCommand, 127},
    {TargetCommand, 128}, {TargetCommand, 126}, {MoveCommand, 209}, {MoveCommand, 210},
    // 432
    {MoveCommand, 211}, {TargetCommand, 129}, {TargetCommand, 130}, {BranchCommand, 43},
    {MoveCommand, 212}, {MoveCommand, 213}, {MoveCommand, 214}, {MoveCommand, 215},
    {MoveCommand, 216}, {MoveCommand, 217}, {MoveCommand, 218}, {MoveCommand, 219},
    {TargetCommand, 131}, {TargetCommand, 132}, {TargetCommand, 133}, {BranchCommand, 44},
    // 448
    {MoveCommand, 220}, {MoveCommand, 221}, {MoveCommand, 222}, {MoveCommand, 223},
    {MoveCommand, 224}, {MoveCommand, 225}, {MoveCommand, 226}, {TargetCommand, 134},
    {BranchCommand, 45}, {MoveCommand, 227}, {MoveCommand, 228}, {MoveCommand, 229},
    {TargetCommand, 135}, {TargetCommand, 136}, {BranchCommand, 46}, {MoveCommand, 230},
    // 464
    {MoveCommand, 231}, {MoveCommand, 232}, {MoveCommand, 233}, {TargetCommand, 137},
    {TargetCommand, 136}, {BranchCommand, 47}, {MoveCommand, 234}, {MoveCommand, 235},
    {MoveCommand, 236}, {TargetCommand, 138}, {MoveCommand, 233}, {TargetCommand, 137},
    {TargetCommand, 136}, {BranchCommand, 47}, {MoveCommand, 237}, {MoveCommand, 238},
    // 480
    {MoveCommand, 236}, {TargetCommand, 139}, {MoveCommand, 239}, {TargetCommand, 137},
    {TargetCommand, 136}, {BranchCommand, 47}, {MoveCommand, 240}, {MoveCommand, 241},
    {MoveCommand, 236}, {TargetCommand, 138}, {MoveCommand, 242}, {TargetCommand, 140},
    {BranchCommand, 48}, {MoveCommand, 243}, {MoveCommand, 244}, {TargetCommand, 141},
    // 496
    {TargetCommand, 142}, {MoveCommand, 245}, {TargetCommand, 143}, {BranchCommand, 49},
    {MoveCommand, 246}, {MoveCommand, 247}, {TargetCommand, 141}, {TargetCommand, 142},
    {MoveCommand, 248}, {MoveCommand, 249}, {MoveCommand, 250}, {TargetCommand, 144},
    {TargetCommand, 145}, {TargetCommand, 146}, {BranchCommand, 50}, {MoveCommand, 251},
    // 512
    {MoveCommand, 252}, {MoveCommand, 253}, {TargetCommand, 147}, {TargetCommand, 148},
    {TargetCommand, 149}, {BranchCommand, 51}, {MoveCommand, 254}, {MoveCommand, 255},
    {MoveCommand, 256}, {MoveCommand, 257}, {MoveCommand, 258}, {TargetCommand, 150},
    {TargetCommand, 151}, {TargetCommand, 152}, {BranchCommand, 52}, {MoveCommand, 220},
    // 528
    {MoveCommand, 259}, {MoveCommand, 260}, {MoveCommand, 261}, {TargetCommand, 153},
    {BranchCommand, 53}, {MoveCommand, 262}, {MoveCommand, 263}, {MoveCommand, 264},
    {MoveCommand, 265}, {TargetCommand, 154}, {BranchCommand, 54}, {MoveCommand, 266},
    {TargetCommand, 155}, {BranchCommand, 10}, {MoveCommand, 267}, {TargetCommand, 0},
    // 544
    {BranchCommand, 55}, {MoveCommand, 268}, {TargetCommand, 156}, {TargetCommand, 157},
    {TargetCommand, 158}, {TargetCommand, 159}, {TargetCommand, 160}, {TargetCommand, 161},
    {TargetCommand, 162}, {MoveCommand, 269}, {BranchCommand, 56}, {MoveCommand, 270},
    {TargetCommand, 156}, {TargetCommand, 163}, {TargetCommand, 164}, {TargetCommand, 165},
    // 560
    {TargetCommand, 166}, {TargetCommand, 167}, {TargetCommand, 168}, {MoveCommand, 271},
    {BranchCommand, 56}, {MoveCommand, 272}, {TargetCommand, 169}, {TargetCommand, 170},
    {TargetCommand, 171}, {TargetCommand, 172}, {TargetCommand, 173}, {TargetCommand, 174},
    {TargetCommand, 175}, {MoveCommand, 273}, {BranchCommand, 57}, {MoveCommand, 274},
    // 576
    {MoveCommand, 275}, {MoveCommand, 276}, {TargetCommand, 54}, {TargetCommand, 55},
    {TargetCommand, 56}, {TargetCommand, 57}, {TargetCommand, 58}, {TargetCommand, 59},
    {TargetCommand, 60}, {TargetCommand, 176}, {BranchCommand, 25}, {MoveCommand, 146},
    {MoveCommand, 147}, {MoveCommand, 277}, {TargetCommand, 177}, {MoveCommand, 278},
    // 592
    {TargetCommand, 178}, {BranchCommand, 58}, {MoveCommand, 279}, {TargetCommand, 179},
    {BranchCommand, 59}, {MoveCommand, 280}, {TargetCommand, 180}, {BranchCommand, 0},
    {MoveCommand, 281}, {TargetCommand, 181}, {TargetCommand, 182}, {BranchCommand, 60},
    {MoveCommand, 282}, {TargetCommand, 183}, {BranchCommand, 31}, {MoveCommand, 283},
    // 608
    {TargetCommand, 184}, {TargetCommand, 185}, {BranchCommand, 61}, {MoveCommand, 284},
    {TargetCommand, 186}, {TargetCommand, 187}, {TargetCommand, 188}, {BranchCommand, 38},
    {MoveCommand, 285}, {TargetCommand, 118}, {TargetCommand, 187}, {TargetCommand, 188},
    {BranchCommand, 38}, {MoveCommand, 286}, {TargetCommand, 62}, {TargetCommand, 63},
    // 624
    {TargetCommand, 64}, {TargetCommand, 65}, {TargetCommand, 66}, {TargetCommand, 67},
    {TargetCommand, 60}, {TargetCommand, 189}, {BranchCommand, 25}, {MoveCommand, 149},
    {MoveCommand, 147}, {MoveCommand, 287}, {TargetCommand, 183}, {BranchCommand, 0},
    {MoveCommand, 288}, {TargetCommand, 190}, {BranchCommand, 62}, {MoveCommand, 289},
    // 640
    {TargetCommand, 191}, {BranchCommand, 31}, {MoveCommand, 290}, {TargetCommand, 191},
    {BranchCommand, 31}, {MoveCommand, 291}, {TargetCommand, 190}, {BranchCommand, 31},
    {MoveCommand, 292}, {TargetCommand, 192}, {MoveCommand, 293}, {MoveCommand, 21},
    {MoveCommand, 294}, {MoveCommand, 295}, {TargetCommand, 193}, {MoveCommand, 296},
    // 656
    {TargetCommand, 194}, {MoveCommand, 297}, {MoveCommand, 298}, {TargetCommand, 195},
    {MoveCommand, 297}, {MoveCommand, 299}, {MoveCommand, 300}, {MoveCommand, 301},
    {MoveCommand, 302}, {MoveCommand, 303}, {MoveCommand, 304}, {MoveCommand, 305},
    {MoveCommand, 306}, {MoveCommand, 307}, {MoveCommand, 308}, {MoveCommand, 309},
    // 672
    {MoveCommand, 310}, {MoveCommand, 311}, {MoveCommand, 312}, {MoveCommand, 313},
    {MoveCommand, 314}, {MoveCommand, 315}, {MoveCommand, 316}, {MoveCommand, 317},
    {MoveCommand, 314}, {MoveCommand, 318}, {MoveCommand, 308}, {MoveCommand, 319},
    {MoveCommand, 320}, {MoveCommand, 315}, {MoveCommand, 321}, {MoveCommand, 322},
    // 688
    {MoveCommand, 314}, {MoveCommand, 315}, {MoveCommand, 316}, {MoveCommand, 322},
    {MoveCommand, 314}, {MoveCommand, 323}, {MoveCommand, 324}, {MoveCommand, 325},
    {TargetCommand, 196}, {BranchCommand, 63}, {MoveCommand, 323}, {MoveCommand, 324},
    {MoveCommand, 326}, {TargetCommand, 196}, {BranchCommand, 63}, {MoveCommand, 327},
    // 704
    {MoveCommand, 328}, {MoveCommand, 329}, {TargetCommand, 197}, {BranchCommand, 64},
    {MoveCommand, 330}, {MoveCommand, 328}, {MoveCommand, 331}, {TargetCommand, 196},
    {BranchCommand, 63}, {MoveCommand, 332}, {TargetCommand, 192}, {MoveCommand, 333},
    {MoveCommand, 334}, {MoveCommand, 335}, {TargetCommand, 198}, {MoveCommand, 336},
    // 720
    {MoveCommand, 337}, {MoveCommand, 338}, {TargetCommand, 199}, {BranchCommand, 65},
    {MoveCommand, 339}, {MoveCommand, 340}, {MoveCommand, 341}, {TargetCommand, 199},
    {BranchCommand, 65}, {MoveCommand, 342}, {MoveCommand, 343}, {MoveCommand, 344},
    {TargetCommand, 3}, {BranchCommand, 66}, {MoveCommand, 345}, {MoveCommand, 346},
    // 736
    {MoveCommand, 347}, {TargetCommand, 3}, {BranchCommand, 66}, {MoveCommand, 348},
    {TargetCommand, 200}, {TargetCommand, 201}, {MoveCommand, 349}, {MoveCommand, 350},
    {BranchCommand, 67}, {MoveCommand, 351}, {TargetCommand, 200}, {TargetCommand, 202},
    {MoveCommand, 352}, {MoveCommand, 353}, {BranchCommand, 67}, {MoveCommand, 354},
    // 752
    {MoveCommand, 355}, {MoveCommand, 356}, {MoveCommand, 357}, {MoveCommand, 358},
    {TargetCommand, 203}, {TargetCommand, 204}, {MoveCommand, 359}, {BranchCommand, 68},
    {MoveCommand, 360}, {TargetCommand, 205}, {TargetCommand, 206}, {TargetCommand, 207},
    {TargetCommand, 208}, {MoveCommand, 361}, {MoveCommand, 362}, {MoveCommand, 363},
    // 768
    {TargetCommand, 209}, {TargetCommand, 210}, {TargetCommand, 211}, {TargetCommand, 208},
    {MoveCommand, 361}, {MoveCommand, 362}, {MoveCommand, 364}, {MoveCommand, 365},
    {MoveCommand, 366}, {MoveCommand, 367}, {MoveCommand, 368}, {MoveCommand, 369},
    {MoveCommand, 370}, {TargetCommand, 212}, {BranchCommand, 69}, {MoveCommand, 371},
    // 784
    {MoveCommand, 372}, {MoveCommand, 373}, {MoveCommand, 374}, {MoveCommand, 375},
    {TargetCommand, 212}, {BranchCommand, 69}, {MoveCommand, 376}, {MoveCommand, 377},
    {MoveCommand, 378}, {MoveCommand, 379}, {MoveCommand, 380}, {MoveCommand, 381},
    {TargetCommand, 213}, {BranchCommand, 70}, {MoveCommand, 382}, {MoveCommand, 383},
    // 800
    {MoveCommand, 384}, {MoveCommand, 385}, {MoveCommand, 386}, {MoveCommand, 387},
    {TargetCommand, 213}, {BranchCommand, 70}, {MoveCommand, 388}, {BranchCommand, 12},
};

static Move moves01[389] = {
    // 0
    {TowardPoint, 30, NoVariant, NoVariant, 120, 450, 0, 3119, POINT_XZ(1300, 930)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 1, 2785, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(1300, 930)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 2459, POINT_XZ(1300, 930)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 3, 3104, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 4, 3104, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 5, 3104, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 360, 1, 948, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(1801, 1408)},
    {TowardPoint, 120, 46, 47, 240, 720, 2, 904, POINT_XZ(1801, 1408)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(1924, 1398)},
    {TowardPoint, 120, 46, 47, 240, 720, 2, 926, POINT_XZ(1924, 1398)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 102, POINT_XZ(1930, 1510)},
    {TowardPoint, 120, 46, 47, 240, 720, 2, 860, POINT_XZ(1930, 1510)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 136, POINT_XZ(1740, 1499)},
    {TowardPoint, 120, 46, 47, 240, 720, 2, 827, POINT_XZ(1740, 1499)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 450, 6, 3119, POINT_XZ(1300, 930)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 1, 2700, 0},
    {TowardPoint, 120, 46, 47, 360, 750, 2, 2755, POINT_XZ(1300, 930)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 7, 3119, 0},
    // 20
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 1, 2745, 0},
    {TowardLocation, 15, 45, 46, 15, 15, NoGroup, 170, 0},
    {TowardLocation, 120, 46, 47, 300, 720, 2, 2585, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 8, 3036, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 240, 600, NoGroup, 3040, POINT_XZ(19, -85)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 9, 2665, 0},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(555, 2079)},
    {TowardPoint, 30, 23, 27, 300, 900, 10, 2201, POINT_XZ(555, 2079)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 11, 2645, 0},
    {TowardPoint, 126, 55, 56, 126, 126, NoGroup, 170, POINT_XZ(555, 2079)},
    {TowardPoint, 60, 56, 59, 300, 900, 12, 2585, POINT_XZ(555, 2079)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 13, 1501, 0},
    {TowardPoint, 108, 56, 57, 108, 108, NoGroup, 170, POINT_XZ(555, 2079)},
    {TowardPoint, 60, 57, 60, 300, 900, 14, 1528, POINT_XZ(555, 2079)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(555, 2079)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 1528, POINT_XZ(555, 2079)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 450, 15, 2603, POINT_XZ(1455, 2260)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(555, 2079)},
    {TowardPoint, 30, 23, 27, 300, 900, 16, 2585, POINT_XZ(555, 2079)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 13, 2341, 0},
    // 40
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(1455, 2260)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 1528, POINT_XZ(1455, 2260)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 204, POINT_XZ(555, 2079)},
    {TowardPoint, 30, 23, 27, 300, 900, 17, 1528, POINT_XZ(555, 2079)},
    {TowardPoint, 30, 48, 48, 450, 720, 0, 3161, POINT_XZ(558, 2079)},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 450, 11, 3104, POINT_XZ(555, 2079)},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, 18, 491, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, 19, 491, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 300, 20, 2525, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 20, 2609, POINT_XZ(3682, 800)},
    {TowardLocation, 57, 26, 23, 57, 57, NoGroup, 893, 0},
    {TowardLocation, 30, 23, 27, 300, 900, 21, 1244, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 300, 13, 2131, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 300, 13, 2124, POINT_XZ(3465, 753)},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 13, 2117, POINT_XZ(3682, 800)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(3682, 800)},
    {TowardPoint, 30, 46, 47, 300, 720, 22, 2257, POINT_XZ(3682, 800)},
    {TowardPoint, 30, NoVariant, NoVariant, 900, 900, 23, 970, POINT_XZ(59, -87)},
    {TowardPoint, 30, NoVariant, NoVariant, 900, 900, 24, 970, POINT_XZ(59, -87)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 25, 1244, POINT_XZ(56, -13)},
    // 60
    {TowardPoint, 30, 18, NoVariant, 90, 180, NoGroup, 2948, POINT_XZ(56, -13)},
    {TowardPoint, 30, NoVariant, NoVariant, 900, 900, 23, 970, POINT_XZ(56, -13)},
    {TowardPoint, 30, NoVariant, NoVariant, 900, 900, 24, 970, POINT_XZ(56, -13)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 13, 1537, 0},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(0, 0)},
    {TowardPoint, 120, 23, 27, 450, 900, 26, 970, POINT_XZ(0, 0)},
    {TowardPoint, 102, 86, 87, 102, 102, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 87, 88, 300, 720, 27, 970, POINT_XZ(0, 0)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 600, 24, 1411, POINT_XZ(59, -87)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 13, 1447, 0},
    {TowardPoint, 120, 23, 27, 300, 900, 28, 970, POINT_XZ(0, 0)},
    {TowardPoint, 78, 84, 24, 78, 78, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 24, 85, 240, 600, NoGroup, 970, POINT_XZ(0, 0)},
    {TowardLocation, 30, 22, NoVariant, 240, 450, 29, 2477, 0},
    {TowardPoint, 57, 26, 84, 57, 57, NoGroup, 170, POINT_XZ(0, 0)},
    {TowardPoint, 120, 84, 27, 300, 600, 30, 970, POINT_XZ(0, 0)},
    {TowardPoint, 126, 87, 25, 126, 126, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 25, 88, 300, 900, NoGroup, 970, POINT_XZ(0, 0)},
    {TowardLocation, 30, 22, NoVariant, 240, 450, NoGroup, 2441, 0},
    {TowardPoint, 102, 86, 87, 102, 102, NoGroup, 170, POINT_XZ(0, 0)},
    // 80
    {TowardPoint, 120, 87, 88, 240, 600, 7, 1528, POINT_XZ(0, 0)},
    {TowardPoint, 81, 82, 25, 81, 81, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 25, 83, 300, 900, NoGroup, 1528, POINT_XZ(0, 0)},
    {TowardLocation, 30, 48, 48, 240, 600, 7, 1164, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 7, 1254, 0},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 893, POINT_XZ(0, 0)},
    {TowardPoint, 120, 23, 27, 300, 900, 31, 1244, POINT_XZ(0, 0)},
    {TowardPoint, 129, 87, 25, 129, 129, NoGroup, 1314, POINT_XZ(0, 0)},
    {TowardPoint, 120, 25, 88, 240, 600, NoGroup, 1244, POINT_XZ(0, 0)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 600, 23, 1284, POINT_XZ(59, -87)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 32, 1519, 0},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(0, 0)},
    {TowardPoint, 120, 23, 27, 300, 900, 33, 1528, POINT_XZ(0, 0)},
    {TowardPoint, 81, 89, 24, 81, 81, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 24, 90, 240, 600, NoGroup, 1528, POINT_XZ(0, 0)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 600, 34, 1411, POINT_XZ(59, -87)},
    {TowardPoint, 30, NoVariant, NoVariant, 400, 900, 35, 970, POINT_XZ(-47, -105)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 900, 36, 970, POINT_XZ(-47, -105)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 37, 2916, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 900, 38, 2916, POINT_XZ(2653, 3297)},
    // 100
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 39, 2591, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 900, 39, 2555, POINT_XZ(2653, 3297)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 893, POINT_XZ(2653, 3297)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 2579, POINT_XZ(2653, 3297)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 20, 3089, 0},
    {TowardPoint, 54, 50, 51, 54, 54, NoGroup, 170, POINT_XZ(2702, 3018)},
    {TowardPoint, 120, 51, 53, 450, 900, 40, 2988, POINT_XZ(2702, 3018)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 41, 3089, 0},
    {TowardPoint, 54, 52, 53, 54, 54, NoGroup, 170, POINT_XZ(2702, 3018)},
    {TowardPoint, 255, 53, 55, 450, 900, 42, 2988, POINT_XZ(2702, 3018)},
    {TowardPoint, 54, 50, 51, 54, 54, NoGroup, 170, POINT_XZ(4206, 3007)},
    {TowardPoint, 255, 51, 53, 450, 900, 43, 2988, POINT_XZ(4206, 3007)},
    {TowardPoint, 54, 52, 53, 54, 54, NoGroup, 170, POINT_XZ(4206, 3007)},
    {TowardPoint, 255, 53, 55, 300, 900, 44, 2988, POINT_XZ(4206, 3007)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 20, 2040, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 600, 45, 1963, 114},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 600, 45, 2166, 115},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 46, 2040, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 600, 47, 1963, 114},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 600, 47, 2166, 115},
    // 120
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 48, 1734, 0},
    {TowardLocation, 15, 45, 46, 15, 15, NoGroup, 1314, 114},
    {TowardLocation, 30, 46, 47, 240, 600, 49, 1750, 114},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 600, 50, 1654, 115},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 51, 3044, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 52, 2630, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 53, 2720, POINT_XZ(-110, -130)},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 53, 2695, POINT_XZ(110, -132)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, NoGroup, 3056, 22},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 20, 2932, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 13, 2932, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 54, 1582, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 1564, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 13, 1582, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 1564, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 55, 51, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(-46, -350)},
    {TowardPoint, 120, 46, 47, 300, 600, 56, 187, POINT_XZ(-46, -350)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(-127, -257)},
    {TowardPoint, 120, 46, 47, 240, 600, 56, 153, POINT_XZ(-127, -257)},
    // 140
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 102, POINT_XZ(-127, -79)},
    {TowardPoint, 120, 46, 47, 240, 600, 56, 119, POINT_XZ(-127, -79)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 136, POINT_XZ(87, -9)},
    {TowardPoint, 120, 46, 47, 240, 600, 56, 85, POINT_XZ(87, -9)},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 68, 0},
    {TowardLocation, 240, 69, NoVariant, 240, 600, 57, 743, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 58, 395, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 59, 419, 2},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 60, 659, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 61, 395, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 62, 1902, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 63, 1878, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 64, 1902, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 65, 1878, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 64, 249, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(-46, -141)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 235, POINT_XZ(-46, -141)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(-1, -95)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 221, POINT_XZ(-1, -95)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 102, POINT_XZ(28, -144)},
    // 160
    {TowardPoint, 120, 46, 47, 240, 600, 2, 263, POINT_XZ(28, -144)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 66, 305, 0},
    {TowardLocation, 240, 69, NoVariant, 240, 600, 67, 575, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 68, 431, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 59, 407, 2},
    {TowardLocation, 30, 18, NoVariant, 120, 240, NoGroup, 455, 107},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 60, 467, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 69, 431, 0},
    {TowardLocation, 180, 69, NoVariant, 240, 600, 70, 2625, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 71, 3119, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 13, 3119, 0},
    {TowardLocation, 30, 48, 48, 180, 600, 72, 3146, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 240, 600, 73, 3152, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 300, 74, 2810, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 4, 3119, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 75, 1324, 0},
    {TowardLocation, 123, 96, NoVariant, 246, 369, NoGroup, 1374, 0},
    {TowardLocation, 108, 77, NoVariant, 108, 216, NoGroup, 1144, 0},
    {TowardPoint, 180, 97, NoVariant, 180, 180, NoGroup, 1294, POINT_XZ(-20, -44)},
    {TowardLocation, 150, 69, NoVariant, 240, 600, 76, 2968, 0},
    // 180
    {TowardLocation, 150, 69, NoVariant, 240, 450, 77, 2465, 0},
    {TowardPoint, 33, 23, 20, 33, 33, NoGroup, 1314, POINT_XZ(-20, -44)},
    {TowardPoint, 60, 20, 24, 300, 600, 78, 970, POINT_XZ(-20, -44)},
    {TowardLocation, 30, 48, 48, 180, 450, 79, 2860, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 80, 2465, 0},
    {TowardPoint, 60, 20, 24, 240, 450, 78, 970, POINT_XZ(-20, -44)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 81, 2840, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 4, 2936, POINT_XZ(-20, -44)},
    {TowardPoint, 94, 34, NoVariant, 94, 94, NoGroup, 2830, POINT_XZ(-20, -44)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 4, 2924, POINT_XZ(-20, -44)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 82, 2936, POINT_XZ(-20, -44)},
    {TowardPoint, 150, 52, NoVariant, 150, 150, NoGroup, 2830, POINT_XZ(-20, -44)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 82, 2924, POINT_XZ(-20, -44)},
    {TowardPoint, 30, 48, 48, 150, 300, 83, 2936, POINT_XZ(-20, -44)},
    {TowardPoint, 94, 34, NoVariant, 94, 94, NoGroup, 2940, POINT_XZ(-20, -44)},
    {TowardPoint, 30, 48, 48, 240, 600, 83, 2952, POINT_XZ(-20, -44)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 37, 2936, POINT_XZ(-20, -44)},
    {TowardPoint, 94, 34, NoVariant, 94, 94, NoGroup, 2830, POINT_XZ(-20, -44)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 37, 2924, POINT_XZ(-20, -44)},
    {TowardPoint, 153, 31, NoVariant, 153, 153, NoGroup, 2830, POINT_XZ(-20, -44)},
    // 200
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 32, 2264, 0},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(4, 6)},
    {TowardPoint, 180, 23, 27, 450, 900, 84, 1662, POINT_XZ(4, 6)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 600, 34, 2222, POINT_XZ(56, -13)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 13, 2573, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 900, 85, 2519, POINT_XZ(65, -70)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 600, 24, 1838, POINT_XZ(56, -13)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 600, 13, 1854, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 900, 85, 1846, POINT_XZ(65, -70)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 1344, POINT_XZ(0, 0)},
    {TowardPoint, 210, 23, 27, 450, 900, 28, 1662, POINT_XZ(0, 0)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 86, 2005, 0},
    {TowardLocation, 29, 66, 67, 29, 29, NoGroup, 1314, 0},
    {TowardLocation, 100, 67, 68, 300, 900, NoGroup, 2019, 0},
    {TowardPoint, 255, 81, NoVariant, 462, 462, NoGroup, 1244, POINT_XZ(56, -13)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 87, 1003, 0},
    {TowardPoint, 33, 23, 20, 33, 33, NoGroup, 893, POINT_XZ(0, 0)},
    {TowardLocation, 42, 55, 21, 42, 42, NoGroup, 204, 0},
    {TowardPoint, 30, 20, 24, 150, 240, 88, 970, POINT_XZ(0, 0)},
    {TowardLocation, 30, 21, 56, 150, 240, 89, 937, 0},
    // 220
    {TowardPoint, 29, 66, 67, 29, 29, NoGroup, 1036, POINT_XZ(0, 0)},
    {TowardPoint, 200, 67, 68, 300, 600, NoGroup, 1025, POINT_XZ(0, 0)},
    {TowardLocation, 60, NoVariant, NoVariant, 240, 720, 90, 1636, 0},
    {TowardLocation, 33, 23, 70, 33, 33, NoGroup, 893, 0},
    {TowardLocation, 80, 80, 22, 80, 80, NoGroup, 204, 0},
    {TowardLocation, 120, 70, 24, 240, 600, 91, 1555, 0},
    {TowardLocation, 120, 22, 57, 240, 600, 92, 970, 0},
    {TowardPoint, 29, 66, 67, 29, 29, NoGroup, 136, POINT_XZ(0, 0)},
    {TowardPoint, 240, 67, 68, 360, 720, NoGroup, 1645, POINT_XZ(0, 0)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 75, 2145, 0},
    {TowardPoint, 18, 92, 92, 18, 18, NoGroup, 1314, POINT_XZ(0, 0)},
    {TowardPoint, 108, 93, NoVariant, 324, 648, 93, 2306, POINT_XZ(0, 0)},
    {TowardPoint, 141, 82, NoVariant, 141, 141, NoGroup, 2313, POINT_XZ(-32, -39)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 75, 1694, 0},
    {TowardPoint, 18, 86, 87, 18, 18, NoGroup, 1314, POINT_XZ(0, 0)},
    {TowardPoint, 240, 87, 88, 300, 900, NoGroup, 970, POINT_XZ(0, 0)},
    {TowardPoint, 141, 82, NoVariant, 141, 141, NoGroup, 1678, POINT_XZ(-32, -39)},
    {AwayFromPoint, 18, 89, 90, 18, 18, NoGroup, 1314, POINT_XZ(65, -70)},
    {AwayFromPoint, 255, 90, 91, 600, 1200, NoGroup, 970, POINT_XZ(65, -70)},
    {TowardLocation, 100, NoVariant, NoVariant, 100, 200, 75, 1694, 0},
    // 240
    {TowardPoint, 29, 83, 84, 29, 29, NoGroup, 1314, POINT_XZ(0, 0)},
    {TowardPoint, 255, 84, 85, 450, 900, NoGroup, 970, POINT_XZ(0, 0)},
    {TowardLocation, 150, 69, NoVariant, 240, 450, 94, 2012, 0},
    {TowardPoint, 49, 71, 70, 49, 49, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 150, 70, 72, 180, 300, 95, 1991, POINT_XZ(0, 0)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 300, 80, 2012, 0},
    {TowardPoint, 33, 23, 20, 33, 33, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 120, 20, 24, 240, 600, 78, 1991, POINT_XZ(0, 0)},
    {TowardLocation, 240, 69, 69, 240, 600, 96, 2334, 0},
    {TowardPoint, 42, 73, 51, 42, 42, NoGroup, 170, POINT_XZ(0, 0)},
    {TowardPoint, 30, 51, 74, 180, 300, 97, 970, POINT_XZ(0, 0)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, 98, 2194, 0},
    {TowardPoint, 42, 55, 21, 42, 42, NoGroup, 170, POINT_XZ(0, 0)},
    {TowardPoint, 30, 21, 56, 120, 240, 99, 970, POINT_XZ(0, 0)},
    {TowardLocation, 180, 69, 69, 300, 900, 94, 882, 0},
    {TowardPoint, 49, 71, 70, 49, 49, NoGroup, 893, POINT_XZ(0, 0)},
    {TowardPoint, 146, 73, 51, 146, 146, NoGroup, 204, POINT_XZ(0, 0)},
    {TowardPoint, 255, 70, 24, 600, 900, 95, 970, POINT_XZ(0, 0)},
    {TowardPoint, 255, 51, 74, 600, 900, 100, 970, POINT_XZ(0, 0)},
    {TowardPoint, 255, 67, 68, 600, 900, 73, 1058, POINT_XZ(0, 0)},
    // 260
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 73, 2916, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 300, 720, 73, 2912, POINT_XZ(2219, 1377)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 1, 2483, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 300, 720, 1, 2471, POINT_XZ(2219, 1377)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 893, POINT_XZ(2219, 1377)},
    {TowardPoint, 120, 46, 47, 240, 600, 101, 2495, POINT_XZ(2219, 1377)},
    {TowardLocation, 120, 48, 48, 240, 600, 102, 3161, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 103, 3104, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 54, 1124, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 1224, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 4, 1124, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 1224, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 55, 755, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 900, NoGroup, 671, 0},
    {TowardLocation, 15, 45, 46, 15, 15, NoGroup, 707, 0},
    {TowardLocation, 120, 46, 47, 300, 720, 2, 1014, 0},
    {TowardLocation, 240, 69, 69, 240, 900, 57, 719, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 9, 1244, 0},
    {TowardLocation, 240, 69, 69, 240, 900, 104, 3161, 0},
    {TowardLocation, 30, 19, 19, 180, 300, 105, 3149, 0},
    // 280
    {TowardLocation, 240, 69, 69, 240, 900, 106, 3203, 0},
    {TowardLocation, 120, 48, 48, 240, 900, 102, 2888, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 106, 3152, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 32, 2944, 0},
    {TowardLocation, 30, 69, 69, 240, 900, 107, 2820, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 108, 2875, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 109, 659, 0},
    {TowardLocation, 120, 69, 69, 240, 900, 70, 3161, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 74, 3155, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, 18, 3104, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, 110, 3104, 0},
    {AwayFromPoint, 30, NoVariant, NoVariant, 240, 450, 111, 3104, POINT_XZ(3044, 2173)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 13, 1686, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 13, 2815, 0},
    {TowardLocation, 120, 46, 47, 240, 600, 2, 2765, 0},
    {TowardLocation, 30, 21, NoVariant, 180, 450, NoGroup, 2855, 0},
    {TowardLocation, 120, 69, 69, 240, 900, 112, 3188, 0},
    {TowardLocation, 30, 18, NoVariant, 180, 300, NoGroup, 3179, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 113, 3185, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 114, 970, POINT_XZ(-55, -73)},
    // 300
    {TowardPoint, 30, NoVariant, NoVariant, 900, 900, 115, 970, POINT_XZ(-55, -73)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 8, 2936, 89},
    {TowardLocation, 15, 45, 46, 15, 15, NoGroup, 170, 89},
    {TowardLocation, 120, 46, 47, 300, 900, 22, 2650, 89},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 114, 1244, POINT_XZ(-55, -73)},
    {TowardPoint, 33, 23, 20, 33, 33, NoGroup, 170, POINT_XZ(-55, -73)},
    {TowardPoint, 117, 100, 24, 234, 585, 116, 970, POINT_XZ(-55, -73)},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 900, 117, 2988, POINT_XZ(-26, -102)},
    {TowardPoint, 54, 63, 63, 54, 54, NoGroup, 2830, POINT_XZ(-26, -102)},
    {TowardPoint, 94, 91, NoVariant, 94, 94, NoGroup, 893, POINT_XZ(-26, -102)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 900, 117, 893, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 450, 118, 3016, POINT_XZ(-26, -102)},
    {TowardPoint, 54, 66, 66, 54, 54, NoGroup, 2924, POINT_XZ(-26, -102)},
    {TowardPoint, 94, 90, NoVariant, 94, 94, NoGroup, 893, POINT_XZ(-26, -102)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 118, 893, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 450, 118, 2988, POINT_XZ(-26, -102)},
    {TowardPoint, 54, 66, 66, 54, 54, NoGroup, 2992, POINT_XZ(-26, -102)},
    {TowardPoint, 94, 90, NoVariant, 94, 94, NoGroup, 893, POINT_XZ(-9, -88)},
    {TowardPoint, 30, NoVariant, NoVariant, 120, 450, 119, 2980, POINT_XZ(-26, -102)},
    {TowardPoint, 94, 34, NoVariant, 94, 94, NoGroup, 893, POINT_XZ(-9, -88)},
    // 320
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 120, 893, 0},
    {TowardPoint, 54, 66, 66, 54, 54, NoGroup, 2940, POINT_XZ(-26, -102)},
    {TowardPoint, 94, 34, NoVariant, 94, 94, NoGroup, 893, POINT_XZ(-9, -88)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 450, 13, 2645, POINT_XZ(2653, 3297)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, 23, 27, 450, 900, 121, 2635, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, 23, 27, 450, 900, 122, 2635, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, 48, 48, 180, 450, 123, 2780, POINT_XZ(2653, 3297)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 170, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, 23, 27, 450, 900, 124, 2585, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 450, 125, 2645, POINT_XZ(2653, 3297)},
    {TowardPoint, 30, 23, 27, 450, 900, 126, 2670, POINT_XZ(2653, 3297)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 450, 127, 2650, POINT_XZ(2129, 1562)},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, 128, 3000, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(2129, 1562)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 2655, POINT_XZ(2129, 1562)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 20, 2675, 0},
    {TowardPoint, 54, 50, 51, 54, 54, NoGroup, 170, POINT_XZ(1208, 1716)},
    {TowardPoint, 180, 51, 53, 300, 900, 43, 2650, POINT_XZ(1208, 1716)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 129, 2675, 0},
    // 340
    {TowardPoint, 54, 52, 53, 54, 54, NoGroup, 170, POINT_XZ(1208, 1716)},
    {TowardPoint, 180, 53, 55, 300, 900, 44, 2650, POINT_XZ(1208, 1716)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 32, 2700, 0},
    {TowardPoint, 126, 72, 73, 126, 126, NoGroup, 170, POINT_XZ(1208, 1716)},
    {TowardPoint, 60, 73, 76, 300, 900, 130, 2585, POINT_XZ(1208, 1716)},
    {TowardLocation, 30, NoVariant, NoVariant, 240, 450, 4, 2700, 0},
    {TowardPoint, 108, 68, 69, 108, 108, NoGroup, 170, POINT_XZ(1208, 1716)},
    {TowardPoint, 60, 69, 72, 300, 900, 131, 2585, POINT_XZ(1208, 1716)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 54, 2411, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 600, 132, 2429, POINT_XZ(-37, -35)},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 600, 132, 2435, POINT_XZ(-17, -105)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 13, 2411, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 600, 13, 2429, POINT_XZ(-37, -35)},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 600, 13, 2435, POINT_XZ(-17, -105)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 450, 4, 1456, 0},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 170, POINT_XZ(-37, -35)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 1465, POINT_XZ(-37, -35)},
    {TowardPoint, 15, 45, 46, 15, 15, NoGroup, 204, POINT_XZ(-17, -105)},
    {TowardPoint, 120, 46, 47, 240, 600, 2, 1492, POINT_XZ(-17, -105)},
    {TowardLocation, 255, NoVariant, NoVariant, 240, 600, 133, 1474, 110},
    // 360
    {TowardLocation, 30, 69, 69, 240, 900, 113, 2054, 0},
    {TowardLocation, 30, 18, NoVariant, 180, 300, NoGroup, 2348, 0},
    {TowardLocation, 30, 69, NoVariant, 240, 600, 134, 2355, 110},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 113, 2362, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 180, 300, 135, 1244, POINT_XZ(-32, -39)},
    {TowardPoint, 30, 18, NoVariant, 90, 180, NoGroup, 2948, POINT_XZ(-32, -39)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 15, 2397, 0},
    {TowardPoint, 126, 67, 68, 126, 126, NoGroup, 170, POINT_XZ(4303, 3459)},
    {TowardPoint, 180, 68, 71, 300, 900, 136, 970, POINT_XZ(4303, 3459)},
    {TowardLocation, 126, 55, 56, 126, 126, NoGroup, 204, 0},
    {TowardLocation, 180, 56, 59, 300, 900, 137, 1528, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 600, 4, 2397, 0},
    {TowardPoint, 108, 73, 74, 108, 108, NoGroup, 170, POINT_XZ(4303, 3459)},
    {TowardPoint, 180, 74, 77, 300, 900, 138, 970, POINT_XZ(4303, 3459)},
    {TowardLocation, 108, 56, 57, 108, 108, NoGroup, 204, 0},
    {TowardLocation, 180, 57, 60, 300, 900, 139, 970, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 54, 1806, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 54, 1814, POINT_XZ(4535, 3166)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 893, POINT_XZ(4535, 3166)},
    {TowardPoint, 30, 23, 27, 300, 720, 140, 1822, POINT_XZ(4535, 3166)},
    // 380
    {TowardPoint, 126, 72, 73, 126, 126, NoGroup, 1314, POINT_XZ(4535, 3166)},
    {TowardPoint, 30, 73, 76, 300, 900, 130, 1822, POINT_XZ(4535, 3166)},
    {TowardLocation, 30, NoVariant, NoVariant, 120, 450, 13, 1806, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 240, 600, 13, 1814, POINT_XZ(4535, 3166)},
    {TowardPoint, 57, 26, 23, 57, 57, NoGroup, 893, POINT_XZ(4535, 3166)},
    {TowardPoint, 30, 23, 27, 300, 720, 10, 1870, POINT_XZ(4535, 3166)},
    {TowardPoint, 108, 68, 69, 108, 108, NoGroup, 1314, POINT_XZ(4535, 3166)},
    {TowardPoint, 30, 69, 72, 300, 900, 131, 1822, POINT_XZ(4535, 3166)},
    {TowardLocation, 30, NoVariant, NoVariant, 180, 300, 141, 2948, 97},
};

static Branch branches01[71] = {
    // 0
    {3116, 491}, {2725, 2750}, {849, 1069}, {2760, 2765}, {2968, 491}, {3056, 3044},
    {2680, 2459}, {2271, 2369}, {2543, 2537}, {2089, 2082}, {3149, 3197}, {3140, 3197},
    {2948, 970}, {2513, 2489}, {2243, 2278}, {3048, 3044}, {2561, 2567}, {2159, 2152},
    {1670, 1686}, {3104, 1686}, {2620, 2735}, {2465, 2690}, {1546, 3080}, {1546, 3083},
    // 24
    {17, 0}, {347, 383}, {1726, 491}, {319, 333}, {503, 491}, {2715, 491},
    {3149, 491}, {3140, 2948}, {2790, 491}, {3119, 1686}, {1334, 1364}, {970, 970},
    {2152, 2459}, {2835, 2152}, {2805, 2152}, {2964, 170}, {3028, 3008}, {2952, 170},
    {2940, 170}, {1942, 1949}, {992, 1047}, {1429, 1420}, {2110, 2299}, {1702, 1718},
    // 48
    {1984, 1977}, {2173, 1977}, {2208, 2201}, {2404, 2047}, {1091, 1080}, {2904, 2900},
    {2483, 2531}, {3152, 3197}, {1174, 1154}, {683, 695}, {3176, 3176}, {1080, 3176},
    {2972, 2968}, {2459, 2948}, {3155, 491}, {2660, 2655}, {2640, 2635}, {2685, 2690},
    {2685, 2730}, {2417, 2447}, {1510, 1501}, {2285, 2292}, {1790, 1798},
};

static Target targets01[214] = {
    // 0
    {TowardLocation, NoVariant, 3116, 0}, {TowardLocation, NoVariant, 2675, 0},
    {TowardLocation, NoVariant, 838, 0}, {TowardLocation, NoVariant, 2725, 0},
    {TowardLocation, 18, 3116, 0}, {TowardLocation, NoVariant, 3000, 0},
    {TowardLocation, NoVariant, 2740, 0}, {TowardLocation, NoVariant, 2685, 0},
    // 8
    {TowardLocation, NoVariant, 1501, 0}, {TowardLocation, NoVariant, 2549, 0},
    {TowardLocation, 18, 2257, 0}, {TowardLocation, NoVariant, 2096, 0},
    {TowardLocation, NoVariant, 3146, 0}, {TowardLocation, NoVariant, 2525, 0},
    {TowardLocation, NoVariant, 2250, 0}, {TowardLocation, NoVariant, 1384, 0},
    // 16
    {TowardLocation, NoVariant, 1393, 98}, {TowardLocation, NoVariant, 1402, 92},
    {TowardLocation, 18, 2453, 0}, {TowardLocation, 18, 2453, 0},
    {TowardLocation, NoVariant, 1304, 0}, {TowardLocation, 19, 1264, 98},
    {TowardLocation, NoVariant, 1274, 92}, {TowardLocation, 19, 1393, 98},
    // 24
    {TowardLocation, NoVariant, 3048, 0}, {TowardLocation, NoVariant, 2555, 0},
    {TowardLocation, NoVariant, 2033, 0}, {TowardLocation, 19, 2026, 114},
    {TowardLocation, 19, 1956, 115}, {TowardLocation, NoVariant, 2026, 114},
    {TowardLocation, NoVariant, 1956, 115}, {TowardLocation, NoVariant, 1774, 0},
    // 32
    {TowardLocation, NoVariant, 1766, 114}, {TowardLocation, NoVariant, 1758, 115},
    {TowardLocation, NoVariant, 3104, 0}, {TowardLocation, NoVariant, 2620, 0},
    {TowardLocation, NoVariant, 2465, 0}, {TowardLocation, NoVariant, 1582, 0},
    {TowardLocation, 19, 1591, 174}, {TowardLocation, 19, 1600, 173},
    // 40
    {TowardLocation, 19, 1573, 175}, {TowardLocation, 19, 1618, 176},
    {TowardLocation, 19, 1627, 177}, {TowardLocation, NoVariant, 1591, 174},
    {TowardLocation, NoVariant, 1600, 173}, {TowardLocation, NoVariant, 1573, 175},
    {TowardLocation, NoVariant, 1618, 176}, {TowardLocation, NoVariant, 1627, 177},
    // 48
    {TowardLocation, NoVariant, 51, 0}, {TowardLocation, NoVariant, 34, 174},
    {TowardLocation, NoVariant, 34, 173}, {TowardLocation, NoVariant, 34, 175},
    {TowardLocation, NoVariant, 34, 176}, {TowardLocation, NoVariant, 34, 177},
    {TowardLocation, 15, 647, 0}, {TowardLocation, NoVariant, 635, 174},
    // 56
    {TowardLocation, NoVariant, 623, 173}, {TowardLocation, NoVariant, 611, 177},
    {TowardLocation, NoVariant, 599, 175}, {TowardLocation, NoVariant, 587, 176},
    {TowardLocation, 65, 371, 2}, {NoTarget, NoVariant, 359, 0},
    {TowardLocation, NoVariant, 647, 0}, {TowardLocation, 65, 635, 174},
    // 64
    {TowardLocation, 65, 623, 173}, {TowardLocation, 65, 611, 177},
    {TowardLocation, 65, 599, 175}, {TowardLocation, 65, 587, 176},
    {TowardLocation, NoVariant, 1910, 0}, {TowardLocation, 19, 1918, 178},
    {TowardLocation, 19, 1926, 179}, {TowardLocation, 19, 1894, 180},
    // 72
    {TowardLocation, 19, 1886, 181}, {TowardLocation, NoVariant, 1934, 0},
    {TowardLocation, 19, 1918, 178}, {TowardLocation, 19, 1926, 179},
    {TowardLocation, 19, 1894, 180}, {TowardLocation, 19, 1886, 181},
    {TowardLocation, NoVariant, 291, 0}, {TowardLocation, NoVariant, 277, 178},
    // 80
    {TowardLocation, NoVariant, 277, 179}, {TowardLocation, NoVariant, 277, 180},
    {TowardLocation, NoVariant, 277, 181}, {TowardLocation, 15, 443, 0},
    {TowardLocation, NoVariant, 479, 178}, {TowardLocation, NoVariant, 563, 179},
    {TowardLocation, NoVariant, 551, 180}, {TowardLocation, NoVariant, 539, 181},
    // 88
    {TowardLocation, 16, 527, 2}, {TowardLocation, 15, 515, 107},
    {TowardLocation, NoVariant, 443, 0}, {TowardLocation, 65, 479, 178},
    {TowardLocation, 65, 563, 179}, {TowardLocation, 65, 551, 180},
    {TowardLocation, 65, 539, 181}, {TowardLocation, 65, 527, 2},
    // 96
    {TowardLocation, NoVariant, 515, 107}, {TowardLocation, 15, 2615, 0},
    {TowardLocation, 65, 2705, 1}, {TowardLocation, 16, 2710, 2},
    {TowardLocation, NoVariant, 1080, 0}, {TowardLocation, NoVariant, 3143, 0},
    {TowardLocation, NoVariant, 2805, 0}, {TowardLocation, 65, 2800, 1},
    // 104
    {TowardLocation, 65, 2795, 2}, {TowardLocation, NoVariant, 1334, 0},
    {TowardLocation, 16, 1344, 119}, {TowardLocation, 16, 136, 118},
    {TowardLocation, 16, 1354, 94}, {TowardLocation, 16, 1344, 88},
    {TowardLocation, 15, 3194, 0}, {TowardLocation, 15, 2152, 0},
    // 112
    {TowardLocation, 15, 204, 94}, {TowardLocation, NoVariant, 2845, 0},
    {TowardLocation, NoVariant, 2850, 1}, {TowardLocation, NoVariant, 2870, 2},
    {TowardLocation, NoVariant, 2152, 0}, {TowardLocation, NoVariant, 204, 94},
    {TowardLocation, NoVariant, 2362, 0}, {TowardLocation, 19, 1963, 1},
    // 120
    {TowardLocation, 19, 2865, 2}, {TowardLocation, NoVariant, 2390, 0},
    {TowardLocation, 19, 2383, 97}, {TowardLocation, NoVariant, 2376, 91},
    {TowardLocation, NoVariant, 2501, 0}, {TowardLocation, NoVariant, 2507, 97},
    {TowardLocation, NoVariant, 1742, 91}, {TowardLocation, NoVariant, 1830, 0},
    // 128
    {TowardLocation, NoVariant, 1862, 97}, {TowardLocation, NoVariant, 1970, 0},
    {TowardLocation, 16, 102, 91}, {TowardLocation, NoVariant, 915, 0},
    {TowardLocation, 16, 871, 0}, {TowardLocation, 65, 959, 0},
    {TowardLocation, 15, 1438, 0}, {TowardLocation, NoVariant, 2138, 0},
    // 136
    {TowardLocation, 16, 102, 87}, {TowardLocation, NoVariant, 1710, 0},
    {TowardLocation, NoVariant, 204, 90}, {NoTarget, NoVariant, 204, 0},
    {TowardLocation, 15, 1998, 0}, {TowardLocation, 65, 2103, 1},
    {TowardLocation, 65, 2103, 2}, {TowardLocation, NoVariant, 2229, 0},
    // 144
    {TowardLocation, 15, 2327, 0}, {TowardLocation, 16, 2320, 0},
    {TowardLocation, 65, 2215, 0}, {TowardLocation, NoVariant, 2187, 0},
    {TowardLocation, 16, 2180, 0}, {TowardLocation, 65, 2236, 0},
    {TowardLocation, 15, 981, 0}, {TowardLocation, 16, 1113, 0},
    // 152
    {TowardLocation, 65, 1102, 0}, {TowardLocation, NoVariant, 2908, 0},
    {TowardLocation, NoVariant, 2597, 0}, {TowardLocation, NoVariant, 2968, 0},
    {TowardLocation, NoVariant, 1124, 0}, {TowardLocation, 19, 1234, 174},
    {TowardLocation, 19, 1134, 173}, {TowardLocation, 19, 1184, 175},
    // 160
    {TowardLocation, 19, 1194, 176}, {TowardLocation, 19, 1204, 177},
    {TowardLocation, 19, 1214, 77}, {TowardLocation, NoVariant, 1234, 174},
    {TowardLocation, NoVariant, 1134, 173}, {TowardLocation, NoVariant, 1184, 175},
    {TowardLocation, NoVariant, 1194, 176}, {TowardLocation, NoVariant, 1204, 177},
    // 168
    {TowardLocation, NoVariant, 1214, 77}, {TowardLocation, NoVariant, 755, 0},
    {TowardLocation, NoVariant, 767, 174}, {TowardLocation, NoVariant, 779, 173},
    {TowardLocation, NoVariant, 791, 175}, {TowardLocation, NoVariant, 803, 176},
    {TowardLocation, NoVariant, 815, 177}, {TowardLocation, NoVariant, 731, 77},
    // 176
    {TowardLocation, NoVariant, 359, 77}, {TowardLocation, NoVariant, 2650, 0},
    {TowardLocation, 15, 3176, 0}, {TowardLocation, 15, 3173, 0},
    {TowardLocation, 15, 3140, 0}, {TowardLocation, NoVariant, 2880, 0},
    {TowardLocation, 18, 2884, 0}, {TowardLocation, NoVariant, 3158, 0},
    // 184
    {TowardLocation, NoVariant, 2932, 0}, {TowardLocation, 19, 2459, 0},
    {TowardLocation, 15, 2362, 0}, {TowardLocation, 16, 2825, 0},
    {TowardLocation, 65, 2805, 0}, {TowardLocation, 16, 359, 77},
    {TowardLocation, NoVariant, 3140, 0}, {TowardLocation, 19, 3167, 0},
    // 192
    {TowardLocation, NoVariant, 491, 0}, {TowardLocation, NoVariant, 2700, 0},
    {TowardLocation, 15, 3182, 0}, {TowardLocation, NoVariant, 3182, 0},
    {TowardLocation, NoVariant, 2665, 0}, {TowardLocation, NoVariant, 2645, 0},
    {TowardLocation, NoVariant, 2765, 0}, {TowardLocation, NoVariant, 2680, 0},
    // 200
    {TowardLocation, NoVariant, 2411, 0}, {TowardLocation, 19, 2423, 110},
    {TowardLocation, NoVariant, 2423, 110}, {TowardLocation, NoVariant, 1483, 0},
    {TowardLocation, NoVariant, 1344, 110}, {TowardLocation, 15, 2061, 0},
    {TowardLocation, NoVariant, 2068, 110}, {TowardLocation, NoVariant, 2068, 111},
    // 208
    {TowardLocation, 65, 2075, 2}, {TowardLocation, NoVariant, 2061, 0},
    {TowardLocation, 16, 2068, 110}, {TowardLocation, 16, 2068, 111},
    {TowardLocation, NoVariant, 2271, 0}, {TowardLocation, NoVariant, 1782, 0},
};

static ActionGroup groups01[142] = {
    // 0
    {2, 0, 431}, {2, 2, 2920}, {2, 4, 1264}, {3, 6, 3040}, {3, 9, 3092},
    {2, 0, 1429}, {3, 12, 2810}, {2, 0, 17}, {2, 15, 1790}, {3, 9, 2591},
    {3, 17, 3131}, {2, 0, 0}, {2, 20, 2785}, {3, 9, 3083}, {2, 22, 2785},
    {2, 0, 1264}, {2, 24, 1091}, {2, 26, 1091}, {5, 28, 2770}, {4, 33, 3020},
    // 20
    {2, 0, 319}, {2, 24, 2152}, {2, 4, 1870}, {3, 37, 2567}, {3, 40, 2567},
    {2, 43, 491}, {3, 17, 2996}, {1, 45, 34}, {3, 17, 3134}, {2, 46, 767},
    {2, 48, 683}, {4, 50, 3032}, {3, 54, 3080}, {4, 50, 3072}, {3, 37, 3095},
    {2, 57, 0}, {1, 59, 34}, {1, 46, 249}, {4, 60, 1734}, {3, 64, 3098},
    // 40
    {1, 67, 0}, {3, 9, 2920}, {1, 68, 0}, {1, 67, 34}, {1, 68, 34},
    {2, 69, 683}, {2, 15, 1822}, {1, 59, 249}, {2, 71, 3083}, {2, 4, 2785},
    {1, 59, 491}, {1, 0, 0}, {2, 2, 3083}, {1, 73, 491}, {3, 74, 3080},
    {3, 77, 3080}, {2, 4, 767}, {2, 80, 1790}, {4, 82, 2896}, {3, 86, 3076},
    // 60
    {4, 89, 3052}, {5, 93, 2775}, {2, 98, 319}, {1, 100, 221}, {3, 9, 3110},
    {1, 59, 221}, {2, 101, 3119}, {3, 103, 3036}, {4, 106, 3068}, {4, 106, 3064},
    {2, 110, 659}, {4, 112, 3060}, {2, 116, 1264}, {2, 0, 659}, {3, 118, 2561},
    {3, 121, 2920}, {3, 124, 2920}, {2, 124, 3092}, {3, 127, 3101}, {3, 60, 1970},
    // 80
    {4, 130, 2976}, {4, 134, 3076}, {3, 138, 3012}, {2, 141, 68}, {4, 50, 2928},
    {4, 112, 3004}, {3, 121, 3113}, {4, 130, 2956}, {3, 143, 3012}, {4, 146, 2960},
    {2, 138, 2313}, {3, 143, 3107}, {2, 150, 1304}, {2, 152, 2208}, {4, 154, 2920},
    {3, 158, 2920}, {3, 161, 3086}, {2, 164, 1264}, {3, 161, 3048}, {3, 166, 2567},
    // 100
    {2, 164, 659}, {2, 4, 2507}, {2, 6, 659}, {3, 54, 3200}, {2, 124, 1501},
    {4, 169, 2892}, {2, 80, 1264}, {3, 173, 3164}, {3, 173, 3170}, {4, 176, 3024},
    {4, 180, 3020}, {3, 184, 3191}, {2, 187, 319}, {3, 189, 2960}, {3, 192, 3128},
    {3, 195, 2561}, {3, 158, 3122}, {3, 198, 3012}, {4, 112, 2984}, {2, 6, 249},
    // 120
    {1, 46, 277}, {3, 17, 3137}, {3, 17, 3012}, {2, 116, 2313}, {4, 201, 3012},
    {3, 74, 3125}, {4, 205, 2996}, {2, 209, 2603}, {2, 101, 2603}, {2, 15, 1264},
    {2, 211, 1790}, {2, 213, 1790}, {2, 6, 2507}, {1, 73, 221}, {2, 215, 3119},
    {2, 217, 491}, {2, 219, 1790}, {2, 20, 1790}, {2, 221, 1790}, {2, 22, 1790},
    // 140
    {3, 205, 2920}, {3, 89, 2567},
};

static u8 actions01[224] = {
    // 0
     49,   9,   9,  50,  48,  49,  49,  54,  43,   9,  50,  51,  49,   9,  43,  50,
     51,  62,  64,  63,  57,  58,  58,  59,  60,  61,  61,  62,  78,  77,  79,  80,
     81,  79,  78,  80,  81,  63,  64,  65,  66,  67,  51,  81,   4,  89,   9,  77,
     82,  85,  83,  85,  86,  82,  49,   9,  54,  64,  62,  67,  49,  54,  66,  65,
    // 64
      9,  50,  67,  52,  54,  64,  54,   9,  51,  51,  49,   9,  66,  51,   9,  50,
      4,  77,  36,  77,  99,  34,   4,  77,  14,   4,  77,  98,  54,  36,  77,  99,
     34,  35,   9,  66,  54,  67,  50,   4,  77,  54,  36,  77,  34,  35,   4,   6,
      9,  50,  51,  43,  49,  66,   4,  98,   6,   6,  54,   4,   6,  77,  14,  58,
    // 128
     60,  59,   6,  53,  54,   4,  49,   9,  54,  66,   6,   4,  98,   9,   7,  58,
     59,  60,  61,  62,  63,  64,  76,  75,  94,  95,   6,  54,   4,  77,  58,  60,
     78,  53,  54,   4,  61,  76,  61,  62,  64,   6,   4,  77,  98,   4,  53,  77,
      4,  77,  53,  54,  77,  79,  80,  81,  49,  66,  54,  36,  54,  36,  77,  54,
    // 192
      4,  77,  96,  63,  64,  66,   9,  49,  54,  61,  85,  83,  82,  61,  85,  86,
     83,  54,  66,  74,  75,  70,  71,  98,   4,  82,   4,  69,  70,  75,  76,
};

static u8 weights01[3208] = {
    /*    0 */  40,  20,   0,  20,   0,   0,   0,   0,   0,  20,   0,   0,   0,   0,   0,   0,
    /*   16 */   0,  40,  10,   0,  10,   0,   0,   0,   0,   0,  20,   0,   0,   0,   0,   0,
    /*   32 */   0,  20,  30,   0,   0,   0,   0,   0,   0,   0,   0,  10,   0,   0,   0,   0,
    /*   48 */   0,  30,  30,  15,  10,   0,  10,   0,  10,   0,  10,   0,  10,   5,   5,   5,
    /*   64 */   5,   5,   0,  10,  40,   0,   0,   0,   0,   0,   0,   0,   0,  10,   0,   0,
    /*   80 */   0,   0,   0,  30,  20,  60,   0,   0,   0,   0,   0,   0,  30,   0,  10,   0,
    /*   96 */   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,
    /*  112 */   0,   0,   0,   0,   0,   0,   0,  60,   0,   0,   0,   0,  30,   0,   0,   0,
    /*  128 */  10,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /*  144 */ 100,   0,   0,   0,   0,   0,   0,   0,   0,  60,   0,   0,  30,   0,   0,   0,
    /*  160 */   0,   0,  10,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,
    /*  176 */   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,  60,  30,   0,   0,   0,
    /*  192 */   0,   0,   0,   0,  10,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /*  208 */ 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,  50,   0,   0,
    /*  224 */  20,   0,   0,   0,  20,   0,   0,   0,   0,   0,  10,  50,  20,   0,   0,   0,
    /*  240 */   0,   0,  20,   0,   0,   0,   0,   0,  10,  20,  10,   0,  10,   0,  10,   0,
    /*  256 */  20,   5,   5,   5,   5,   0,  10,  50,   0,   0,   0,   0,  25,   0,  15,   0,
    /*  272 */   0,   0,   0,   0,  10,  10,   0,   0,  10,   0,  10,   0,  10,   0,   0,   0,
    /*  288 */   0,  40,  20,  20,  10,   0,  20,   0,  10,   0,  10,   5,   5,   5,   5,   0,
    /*  304 */  10,  30,   0,   0,  20,   0,   0,   0,  10,   0,   0,   0,   0,  30,  10,  30,
    /*  320 */  10,   0,  15,   0,  15,   0,  20,   0,   0,   0,   0,   0,  10,  30,  10,   0,
    /*  336 */  20,   0,  20,   0,  20,   0,   0,   0,   0,   0,   0,  50,  25,   0,   0,   0,
    /*  352 */   0,   0,   0,   5,  20,   0,   0,  70,   0,   5,   5,   5,   5,   5,   5,   0,
    /*  368 */   0,   0,   0,  15,   0,   5,   5,   5,   5,   5,   0,   0,  20,   0,  40,  60,
    /*  384 */  35,   0,   0,   0,   0,   0,   0,   5,   0,   0,   0,  30,  10,   5,   5,   5,
    /*  400 */   5,   5,   5,  10,  10,  10,   0,  40,   5,   5,  10,   5,  10,   0,   5,  10,
    /*  416 */   0,  10,   0,  30,  10,   5,   5,   5,   5,   5,   0,   5,  20,   0,  10,  50,
    /*  432 */  10,   0,   0,   0,   0,  10,  10,  10,  10,   0,   0,  40,   5,   5,  10,   5,
    /*  448 */  10,  10,   5,  10,   0,   0,   0,  50,   5,   5,   5,   5,   5,   5,   0,   0,
    /*  464 */   0,   0,  20,  30,  15,   5,  10,   5,  10,  10,   5,  10,   0,   0,   0,  10,
    /*  480 */   0,   0,  10,   5,  10,  10,   5,  10,  40,   0,   0,  80,  20,   0,   0,   0,
    /*  496 */   0,   0,   0,   0,   0,   0,   0,  70,  20,   0,   0,   0,   0,   0,   0,  10,
    /*  512 */   0,   0,   0,  15,   0,   5,   5,   5,   5,   5,   0,   0,   0,   0,  60,  15,
    /*  528 */   0,   5,  10,   5,  10,   0,   5,  10,   0,  40,   0,  15,   0,   5,  10,   5,
    /*  544 */   0,  10,   5,  10,  40,   0,   0,  10,   0,   5,  10,   0,  10,  10,   5,  10,
    /*  560 */  40,   0,   0,  15,   0,   5,   0,   5,  10,  10,   5,  10,  40,   0,   0,   0,
    /*  576 */  30,   5,  10,   5,  10,  10,  20,  10,   0,   0,   0,  10,   0,   5,   5,   5,
    /*  592 */   5,   0,   5,   5,  20,  40,   0,  10,   0,   5,   5,   5,   0,   5,   5,   5,
    /*  608 */  20,  40,   0,  10,   0,   5,   5,   0,   5,   5,   5,   5,  20,  40,   0,  10,
    /*  624 */   0,   5,   0,   5,   5,   5,   5,   5,  20,  40,   0,  10,   0,   0,   5,   5,
    /*  640 */   5,   5,   5,   5,  20,  40,   0,  40,  10,   5,   5,   5,   5,   5,  10,   5,
    /*  656 */  10,   0,   0,  30,  20,   5,   5,   5,   5,   5,  10,   5,  10,   0,   0,  30,
    /*  672 */  10,   0,   0,   0,   0,   0,   0,  30,  10,  20,   0,  20,  20,   5,   5,   5,
    /*  688 */   5,   5,   5,   0,  10,  20,   0,  30,  20,   5,   5,   5,   5,   5,   5,   0,
    /*  704 */   0,  20,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,
    /*  720 */  40,   5,   5,   5,   5,   5,  10,   5,  10,   5,   5,  10,  15,   5,   5,   5,
    /*  736 */   5,   5,   0,  25,  10,  15,   0,   0,  30,  10,  10,   5,   5,   5,  10,  15,
    /*  752 */  10,   0,   0,  20,  10,   5,   5,   5,   5,   5,   5,   0,  10,  30,   0,  10,
    /*  768 */  10,   0,   5,   5,   5,   5,   5,  30,  10,  15,   0,  10,  15,   5,   0,   5,
    /*  784 */   5,   5,   5,  25,  10,  15,   0,  10,  15,   5,   5,   0,   5,   5,   5,  25,
    /*  800 */  10,  15,   0,  10,  15,   5,   5,   5,   0,   5,   5,  25,  10,  15,   0,  10,
    /*  816 */  15,   5,   5,   5,   5,   0,   5,  25,  10,  15,   0,  60,   0,   0,   0,   0,
    /*  832 */   0,   0,  15,   0,  15,  10,  30,  10,   0,  10,   0,  10,   0,  10,   0,  10,
    /*  848 */  20,  30,  15,   0,  15,   0,  10,   0,  10,   0,  15,   5,  60,   0,   0,   0,
    /*  864 */   0,  15,   0,   0,   0,  15,  10,  45,   0,   0,   0,   0,  10,  15,  25,   5,
    /*  880 */   0,   0,   0,  30,  15,   0,   0,  25,   5,   5,  10,  10,   0,   0,   0,   0,
    /*  896 */ 100,   0,   0,   0,   0,   0,   0,   0,  60,  15,   0,   0,   0,   0,   0,   0,
    /*  912 */   0,  15,  10,  40,   5,   0,   0,   0,  15,  20,  10,  10,   0,   0,  60,   0,
    /*  928 */   0,  15,   0,   0,   0,   0,   0,  15,  10,  85,   0,   0,   0,   0,   5,   5,
    /*  944 */   5,   0,   0,   0,  20,  10,   0,  10,   0,  10,   0,  10,   0,  30,  10,  45,
    /*  960 */   0,   0,   0,   0,  10,  25,  10,  10,   0,   0, 100,   0,   0,   0,   0,   0,
    /*  976 */   0,   0,   0,   0,   0,  76,   5,   0,   0,   0,   3,   3,   3,  10,   0,   0,
    /*  992 */  40,   5,   5,   0,   0,   5,   5,   5,  35,   0,   0,  15,   5,   5,   0,   0,
    /* 1008 */  20,  25,  15,  10,   5,   0,  60,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /* 1024 */  40,  65,   0,   0,   0,   0,   0,   0,   0,   0,   0,  35,   0,   0,   0,   0,
    /* 1040 */   0,   0,   0,   0,   0,   0, 100,  60,   5,   5,   0,   0,  10,  10,  10,   0,
    /* 1056 */   0,   0,  90,   0,   0,   0,  10,   0,   0,   0,   0,   0,   0,  30,  15,   0,
    /* 1072 */  15,   0,  15,   0,  10,   0,  15,   0,  90,   5,   5,   0,   0,   0,   0,   0,
    /* 1088 */   0,   0,   0,  60,  10,  10,   0,   0,   0,   0,   0,  20,   0,   0,  90,   0,
    /* 1104 */   0,   0,   0,   0,   0,   0,  10,   0,   0,  86,   0,   0,   0,   0,   3,   3,
    /* 1120 */   3,   5,   0,   0,  50,  10,   5,   5,   5,   5,   5,   5,   0,  10,  20,  15,
    /* 1136 */   5,   0,   5,   5,   5,   5,  30,  10,  40,  10,  10,   0,  10,  10,  10,   0,
    /* 1152 */  10,   0,  50,  20,   5,   5,   5,   5,   5,   5,   0,   0,   0,  15,  35,   0,
    /* 1168 */  20,   0,  10,  10,  10,   0,  40,  20,   5,   5,   5,   5,   5,   5,   0,  10,
    /* 1184 */  20,  15,   5,   5,   0,   5,   5,   5,  30,  10,  20,  15,   5,   5,   5,   0,
    /* 1200 */   5,   5,  30,  10,  20,  15,   5,   5,   5,   5,   0,   5,  30,  10,  20,  15,
    /* 1216 */   5,   5,   5,   5,   5,   0,  30,  10,  30,  10,   0,   0,   0,   0,   0,   0,
    /* 1232 */  50,  10,  20,  15,   0,   5,   5,   5,   5,   5,  30,  10,  50,  50,   0,   0,
    /* 1248 */   0,   0,   0,   0,   0,   0,  10,  10,  30,   0,  20,   0,  10,  10,  10,   0,
    /* 1264 */  30,  30,   0,   0,   0,   0,  20,   0,  20,   0,  20,  20,   0,   0,   0,   0,
    /* 1280 */   0,   0,   0,  60,  20,  20,   0,   0,   0,   0,  20,  10,   0,  30,  40,  10,
    /* 1296 */  10,  10,   0,  10,  10,   0,   0,  10,  25,  25,  10,   0,  10,   0,  10,  10,
    /* 1312 */  10,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,  20,  15,  15,  15,
    /* 1328 */  10,  15,  10,   0,   0,   0,  40,  10,  10,  10,  10,  10,  10,   0,   0,   0,
    /* 1344 */   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,
    /* 1360 */   0,   0,   0, 100,  50,  10,  10,  10,  10,  10,   0,   0,   0,   0,  40,  10,
    /* 1376 */   0,  10,  10,  10,  10,  10,   0,   0,  45,  15,   0,  10,   0,  10,  10,  10,
    /* 1392 */   0,  45,   0,   0,   0,   0,  35,   0,  20,   0,  30,   0,   0,   0,   0,   0,
    /* 1408 */   0,   0,  70,  30,   0,   0,   0,   0,  30,  10,   0,  30,  65,  20,  10,   0,
    /* 1424 */   0,   5,   0,   0,   0,  60,  20,  10,   0,   0,   5,   5,   0,   0,  85,   5,
    /* 1440 */   0,   0,   0,   5,   5,   0,   0,  10,  35,   0,  25,   0,  10,  10,  10,   0,
    /* 1456 */  20,  20,   0,  20,   0,  20,  10,   0,  10,  30,  30,   0,   0,   0,  15,  15,
    /* 1472 */   0,  10,   0,   0,   0,   0,   0,  60,   0,  40,   0,  20,  20,   0,  20,   0,
    /* 1488 */  10,  20,   0,  10,  30,   0,   0,  30,   0,  15,  15,   0,  10,  20,  30,   0,
    /* 1504 */  30,   0,  10,  10,   0,   0,  20,  25,   0,  25,   0,  10,  10,   0,  10,  20,
    /* 1520 */  20,   0,  20,   0,  15,  10,  15,   0,  90,   0,   0,   0,   0,  10,   0,   0,
    /* 1536 */   0,  10,  25,   0,  35,   0,  10,  10,  10,   0,  55,  20,   5,   5,   5,   5,
    /* 1552 */   5,   0,   0,  95,   0,   0,   0,   0,   5,   0,   0,   0,  45,  20,   5,   5,
    /* 1568 */   5,   5,   5,   0,  10,  20,  15,   5,   5,   0,   5,   5,  35,  10,  55,  10,
    /* 1584 */   5,   5,   5,   5,   5,   0,  10,  20,  15,   0,   5,   5,   5,   5,  35,  10,
    /* 1600 */  20,  15,   5,   0,   5,   5,   5,  35,  10,  30,  10,   0,   0,   0,   0,   0,
    /* 1616 */  50,  10,  20,  15,   5,   5,   5,   0,   5,  35,  10,  20,  15,   5,   5,   5,
    /* 1632 */   5,   0,  35,  10,  30,  20,  20,   0,   0,  10,   5,  15,   0,  75,  10,   5,
    /* 1648 */   0,   0,  10,   0,   0,   0,  20,  20,  20,   0,   0,   0,  30,  10,  85,   0,
    /* 1664 */   0,   5,   5,   5,   0,   0,  50,  35,   0,   0,   0,   0,   0,  15,  15,   5,
    /* 1680 */   0,   0,   0,   0,   0,  80,  60,  40,   0,   0,   0,   0,   0,   0,  20,   5,
    /* 1696 */  30,  10,   0,   0,   0,  35,  55,   5,  10,  10,   0,   0,   0,  20,  40,   0,
    /* 1712 */  10,  10,   0,   0,   0,  40,  60,   5,  10,   0,   0,   0,   0,  25,  70,  20,
    /* 1728 */   0,   0,   0,   0,   0,  10,  30,  20,  20,  20,   0,   0,   0,  10,  20,  10,
    /* 1744 */  35,  10,  25,   0,   0,   0,  40,  10,   0,  10,  30,   0,   0,  10,  30,  15,
    /* 1760 */  15,   0,   0,   0,  30,  10,  20,  10,   0,  10,  50,   0,   0,  10,  35,  15,
    /* 1776 */  20,  20,   0,   0,   0,  10,  20,  20,  20,   0,  20,   0,  10,  10,  40,  40,
    /* 1792 */   0,   0,   0,   0,  10,  10,  45,  45,   0,   0,   0,   0,  10,   0,  10,  20,
    /* 1808 */  20,   0,  30,   0,  10,  10,  10,  20,  20,   0,  30,   0,  15,   5,  40,  50,
    /* 1824 */   0,   0,   0,   0,  10,   0,  25,  10,   0,  10,  30,  10,  15,   0,  20,  10,
    /* 1840 */  30,  10,  30,   0,   0,   0,  20,  20,  15,  15,   0,  10,  20,   0,  20,   5,
    /* 1856 */   0,  20,  35,  10,  10,   0,  20,  40,   0,  10,   0,  10,  20,   0,  30,  60,
    /* 1872 */   0,   0,   0,   0,  10,   0,  30,  10,   0,   0,   0,   0,  40,  20,  10,  10,
    /* 1888 */   5,   5,   5,   0,  40,  25,  10,  10,   5,   5,   0,   5,  40,  25,  40,  10,
    /* 1904 */  10,  10,  10,  10,   0,  10,  70,   0,   5,   5,   5,   5,   0,  10,  10,  10,
    /* 1920 */   0,   5,   5,   5,  40,  25,  10,  10,   5,   0,   5,   5,  40,  25,  50,   0,
    /* 1936 */  10,  10,  10,  10,   0,  10,  55,   5,  10,  10,  20,   0,   0,  60,   5,  15,
    /* 1952 */   0,  20,   0,   0,  30,  10,   0,   0,   0,  60,   0,  40,  10,   0,  10,  40,
    /* 1968 */   0,   0,  40,  10,  20,  10,  20,   0,   0,  60,  10,   0,  10,   0,  15,   5,
    /* 1984 */  45,  10,  10,  10,   0,  20,   5,  85,   0,   0,   0,   0,  10,   5,  50,  10,
    /* 2000 */  10,   0,   0,  20,  10,  20,   5,  30,  10,  35,   0,   0,  30,  15,  10,  20,
    /* 2016 */   0,  15,  10,  70,   0,  20,  10,   0,   0,   0,  30,  10,   0,   0,  60,   0,
    /* 2032 */   0,  40,  10,  20,  20,   0,   0,  10,  30,  20,  20,  20,   0,   0,  10,  40,
    /* 2048 */   0,   0,  10,  30,  20,   0,   0,  20,  25,  25,  15,  15,   0,  50,   0,  20,
    /* 2064 */  20,  10,   0,   0,  30,   0,   0,   0,  10,  60,   0,  10,   0,  10,  10,   0,
    /* 2080 */   0,  70,  50,  15,   0,  15,   0,  20,   0,  50,  10,   0,  10,   0,  20,  10,
    /* 2096 */  30,  25,   0,  25,   0,  10,  10,  60,   5,  20,   0,   0,  10,   5,  50,   5,
    /* 2112 */  10,  10,  25,   0,   0,  10,  20,  30,  25,   0,  10,   5,  15,  30,  20,  20,
    /* 2128 */   0,  10,   5,  20,  20,  30,  10,   0,  15,   5,  40,   0,  15,  10,  35,   0,
    /* 2144 */   0,  30,   5,  30,  10,  25,   0,   0,  70,  10,  10,  10,   0,   0,   0,  60,
    /* 2160 */  10,  10,  10,   0,   0,  10,  40,  10,   0,  10,   0,  40,   0,  45,  15,  10,
    /* 2176 */  10,   0,  15,   5,  40,   0,   0,  10,  20,  20,  10,  30,   0,   0,  10,  25,
    /* 2192 */  25,  10,  30,   5,   0,  15,  20,  20,  10,  85,   0,   0,  15,   0,   0,   0,
    /* 2208 */  80,   0,   0,  15,   0,   0,   5,  80,   0,   0,   0,  15,   0,   5,  30,   0,
    /* 2224 */   0,  30,  10,   0,  30,  45,  20,  10,   0,   0,  15,  10,  45,   0,   0,   0,
    /* 2240 */  15,  30,  10,  20,  10,  25,  30,   0,  10,   5,  20,  10,  30,  25,   0,  10,
    /* 2256 */   5,  50,  20,   0,  20,   0,  10,   0,  25,  30,   0,  15,  15,  15,   0,  40,
    /* 2272 */  20,   0,  20,   0,  10,  10,  20,  15,  25,  30,   0,  10,   0,  70,   0,   0,
    /* 2288 */   0,   0,  20,  10,  80,   0,   0,   0,   0,  20,   0,  60,   5,  10,   0,  25,
    /* 2304 */   0,   0,  40,   0,  10,   0,   0,  50,   0,  50,  30,   0,   0,  20,   0,   0,
    /* 2320 */  50,   0,   0,  10,  25,  10,   5,  40,   0,   0,  25,  20,  10,   5,   0,  15,
    /* 2336 */   0,  35,  25,  20,   5,  20,  25,   0,  25,   0,  20,  10,  30,  10,   0,   0,
    /* 2352 */  30,  30,   0,  20,  10,  30,  30,   0,   0,  10,  40,  10,  20,  20,  10,   0,
    /* 2368 */   0,  40,  25,   0,  25,   0,  10,   0,  30,   0,   0,   0,   0,   0,  70,  45,
    /* 2384 */   0,   0,  35,   0,  20,   0,  55,  15,   0,  10,  10,  10,   0,  30,  20,   0,
    /* 2400 */  20,   0,  20,  10,  30,   0,   0,  10,  20,  10,  30,  50,  20,  20,   0,   0,
    /* 2416 */  10,  60,  10,  20,   0,   0,  10,  20,  10,   0,  30,  30,  10,  20,  10,   0,
    /* 2432 */  40,  30,   0,  20,  10,   0,  30,  40,   0,  20,  40,   0,  25,   0,  15,  70,
    /* 2448 */  10,  20,   0,   0,   0,  60,  20,   0,  10,   0,  10,  80,  10,   0,  10,   0,
    /* 2464 */   0,  50,  30,  10,  10,   0,   0,  20,  10,  40,   0,  20,  10,  20,  30,   0,
    /* 2480 */  35,   0,  15,  20,  20,  30,   0,  20,  10,  30,  40,   0,   0,  30,   0,  20,
    /* 2496 */  35,  25,   0,  10,  10,  25,  10,   0,  15,  40,  10,  30,  50,   0,  10,   0,
    /* 2512 */  10,  20,  40,   0,   0,  30,  10,  20,  40,  15,  15,   0,  10,  20,  30,  20,
    /* 2528 */   0,  20,  10,  20,  25,  35,   0,  20,   0,  70,  10,   0,  15,   5,   0,  60,
    /* 2544 */  10,   0,  15,   5,  10,  50,  20,   0,  10,  10,  10,  20,  20,  40,   0,  10,
    /* 2560 */  10,  30,  30,  20,   0,  10,  10,  30,  30,  30,   0,  10,   0,  25,   5,   0,
    /* 2576 */  20,  35,  15,  40,  10,  20,   0,  30,   0,  90,   0,   0,  10,   0,   0,  20,
    /* 2592 */  30,  30,   0,  10,  10,  20,  25,  35,   0,  10,  10,  40,  30,   0,  15,   5,
    /* 2608 */  10,  40,  20,   0,   0,  30,  10,  60,  10,  15,  10,   5,  20,  30,  30,  10,
    /* 2624 */  10,  40,  20,  25,  10,   5,  20,  25,  25,  20,  10,  80,   0,   0,  20,   0,
    /* 2640 */  70,   0,   0,  20,  10,  50,  30,   0,  10,  10,  70,  30,   0,   0,   0,  70,
    /* 2656 */   0,   0,  30,   0,  60,   0,   0,  30,  10,  40,  30,   0,  20,  10,  60,   0,
    /* 2672 */   0,  40,   0,  20,  60,   0,  10,  10,  70,  10,   0,  10,  10,  60,  20,   0,
    /* 2688 */  10,  10,  60,  30,   0,  10,   0,  30,  30,  10,  20,  10,  30,  40,   0,  20,
    /* 2704 */  10,  75,   0,   0,  10,  15,  80,   0,  10,   0,  10,  70,  20,   0,   0,  10,
    /* 2720 */  30,  10,  30,  20,  10,  30,  50,   0,  10,  10,  70,  20,   0,  10,   0,  30,
    /* 2736 */  30,  30,  10,   0,  50,  20,   0,  20,  10,  10,  60,   0,  20,  10,  30,  60,
    /* 2752 */   0,  10,   0,  80,   0,   0,  10,  10,  40,  40,   0,  10,  10,  40,  50,   0,
    /* 2768 */  10,   0,  25,  10,  25,  25,   5,  40,  10,  30,  10,  10,  45,  40,   0,  10,
    /* 2784 */   5,  20,  50,   0,  20,  10,  60,  20,   0,   0,  20,  70,   0,  10,   0,  20,
    /* 2800 */  60,   0,   0,  10,  30,  60,  10,  10,  10,  10,  40,  20,  20,  10,  10,  20,
    /* 2816 */  40,   0,  20,  20,   0,  35,  25,  25,  15,  50,   5,  15,  20,  10,   0,   0,
    /* 2832 */  60,  40,   0,  65,  10,  10,  10,   5,  30,  20,  20,  20,  10,  45,  10,  20,
    /* 2848 */  20,   5,  60,  10,   0,  10,  20,  20,  30,   0,  30,  20,  35,  20,  20,  20,
    /* 2864 */   5,  40,  30,  20,   0,  10,  45,  30,  20,   0,   5,  45,  10,  20,  15,  10,
    /* 2880 */  75,  10,  10,   5,  80,  10,   5,   5,   0,  60,  30,  10,  10,  10,  20,  20,
    /* 2896 */  50,  10,  20,  20,  35,  55,  10,   0,  30,  50,  10,  10,  20,  65,   5,  10,
    /* 2912 */  20,  60,  10,  10,  30,  40,  20,  10,  10,  30,  30,  20,   0,   0,  80,  20,
    /* 2928 */  15,  35,  35,   5,  60,  20,  10,  10,  40,  60,   0,   0,   0,   0,  90,  10,
    /* 2944 */  50,  25,  15,  10,  90,  10,   0,   0,   0,   0,  95,   5,  10,  45,  35,   5,
    /* 2960 */  30,  20,  10,  20,   0,   0,  85,  15,  75,  20,   5,   0,  75,  15,   5,   5,
    /* 2976 */  10,  20,  40,  30,  30,  70,   0,   0,   5,  20,  20,  40,  20,  80,   0,   0,
    /* 2992 */   0,   0,  70,  30,  10,  30,  40,  10,  30,  40,   0,  30,  10,  25,  25,  40,
    /* 3008 */   0,   5,  95,   0,  10,  30,  20,  10,  10,  90,   0,   0,  10,  30,  40,   5,
    /* 3024 */  30,  20,  30,  10,   0,   5,  80,  15,  20,  30,  10,  10,  30,  40,  10,  20,
    /* 3040 */  40,  30,  10,  20,  40,  50,  10,   0,  40,  40,  10,  10,  30,  20,  20,  10,
    /* 3056 */  35,  35,  10,  20,   5,  30,  30,  35,  40,  30,  10,  10,  40,  30,  10,   5,
    /* 3072 */  10,  30,  30,   5,  30,  10,  10,  20,  30,  10,  20,   5,  40,  40,  30,  50,
    /* 3088 */  20,   0, 100,   0,  10,  40,  40,  35,  35,  20,   5,  30,  40,  10,  30,  10,
    /* 3104 */  60,  30,  10,   5,  50,  40,   5,  50,  30,  10,  40,  30,  70,  20,  10,  50,
    /* 3120 */  40,  10,   5,  10,  20,  50,  10,  30,  30,  10,  60,  10,  30,   5,  10,  40,
    /* 3136 */  20,  10,  20,  70,  80,  10,  10,  75,   5,  20,  70,  25,   5,  80,  15,   5,
    /* 3152 */  75,  15,  10,  60,  20,  20,  85,  10,   5,   0,  90,  10,  20,  30,  40,  60,
    /* 3168 */  35,   5,  20,  40,  30,  95,   0,   5,  95,   5,   0,  70,   0,  30,  60,  10,
    /* 3184 */  30,  40,  20,  40,   0,  40,  60,  30,  30,  40,  80,   5,  15,  85,  15,   0,
    /* 3200 */  20,  10,  20,   0,  70,  30,
};

static s16 locations01[80] = {
    // 0
     61,  62,  38, 139,  57,  59, 156, 141,  92, 118, 158,  51,  81,  40,  41, 152,
    130, 131, 134, 135, 136,  89,  88, 146, 164,  94, 150, 163, 151, 167, 148, 131,
    139,  38,  62,  40,  41,  94, 134, 135, 130, 131, 134, 135, 136, 130, 131,  97,
    152, 163, 164,  87,  94,  57, 139,  89,  88, 159, 146, 141,  62,  85,  91,  92,
    // 64
    148,  47, 154, 153, 155, 156,  41,  40,  51,  45, 158, 118,  81,  59,  82,
};

// Slot 2, resident 2
static Rule rules02[44] = {
    // 0
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 20, 0},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 20, 4},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 10, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 19, 12},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 18, 14},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 18, 17},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 23, 19},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 23, 21},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 27, 23},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 27, 25},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 5, 26, 27},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 25, 32},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 25, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 24, 37},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 24, 41},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 4, 3, 0, 45},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 22, 48},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 21, 51},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 17, 53},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 56},
    // 20
    {LocationFlag0 | CheckCondition, 1, 0x02, 0, 0, 4, 0, 59},
    {LocationFlag0 | CheckCondition, 1, 0x3C, 0, 0, 3, 0, 63},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 9, 8, 66},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 8, 8, 75},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 11, 83},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 11, 87},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 8, 10, 90},
    {CheckLocations | CheckCondition, 1, 0x04, 0, 1, 7, 10, 98},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 10, 105},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 110},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 15, 113},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 116},
    {LocationFlag1 | CheckCondition, 1, 0x02, 0, 0, 4, 0, 119},
    {LocationFlag1 | CheckCondition, 1, 0x3C, 0, 0, 3, 0, 123},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 14, 126},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 13, 127},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 13, 130},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 13, 134},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 16, 137},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 16, 140},
    // 40
    {CheckLocations | CheckCondition, 1, 0x02, 0, 2, 4, 6, 142},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 2, 3, 4, 146},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 149},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 9, 152},
};

static Command commands02[155] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 1}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 2},
    {TargetCommand, 0}, {BranchCommand, 2}, {TargetCommand, 1}, {MoveCommand, 3},
    {MoveCommand, 4}, {BranchCommand, 3}, {MoveCommand, 5}, {BranchCommand, 4},
    // 16
    {BranchCommand, 5}, {MoveCommand, 6}, {BranchCommand, 6}, {MoveCommand, 7},
    {BranchCommand, 3}, {MoveCommand, 8}, {BranchCommand, 6}, {MoveCommand, 9},
    {BranchCommand, 3}, {MoveCommand, 10}, {BranchCommand, 6}, {MoveCommand, 11},
    {TargetCommand, 0}, {BranchCommand, 7}, {TargetCommand, 2}, {MoveCommand, 12},
    // 32
    {MoveCommand, 13}, {BranchCommand, 4}, {BranchCommand, 5}, {MoveCommand, 14},
    {BranchCommand, 6}, {MoveCommand, 15}, {TargetCommand, 3}, {BranchCommand, 8},
    {MoveCommand, 16}, {MoveCommand, 17}, {TargetCommand, 3}, {BranchCommand, 9},
    {MoveCommand, 18}, {MoveCommand, 19}, {TargetCommand, 0}, {BranchCommand, 10},
    // 48
    {MoveCommand, 20}, {TargetCommand, 0}, {BranchCommand, 11}, {MoveCommand, 21},
    {MoveCommand, 22}, {MoveCommand, 23}, {TargetCommand, 0}, {BranchCommand, 11},
    {MoveCommand, 24}, {TargetCommand, 0}, {BranchCommand, 11}, {MoveCommand, 25},
    {TargetCommand, 0}, {BranchCommand, 11}, {BranchCommand, 12}, {MoveCommand, 26},
    // 64
    {TargetCommand, 0}, {BranchCommand, 11}, {MoveCommand, 27}, {TargetCommand, 4},
    {BranchCommand, 13}, {BranchCommand, 14}, {TargetCommand, 5}, {MoveCommand, 28},
    {TargetCommand, 6}, {MoveCommand, 29}, {MoveCommand, 30}, {MoveCommand, 31},
    {TargetCommand, 7}, {BranchCommand, 13}, {TargetCommand, 8}, {MoveCommand, 32},
    // 80
    {TargetCommand, 9}, {MoveCommand, 33}, {MoveCommand, 34}, {MoveCommand, 35},
    {BranchCommand, 15}, {BranchCommand, 16}, {MoveCommand, 36}, {MoveCommand, 37},
    {BranchCommand, 17}, {MoveCommand, 38}, {MoveCommand, 39}, {TargetCommand, 0},
    {BranchCommand, 18}, {BranchCommand, 19}, {TargetCommand, 10}, {MoveCommand, 40},
    // 96
    {TargetCommand, 11}, {MoveCommand, 41}, {MoveCommand, 42}, {TargetCommand, 0},
    {BranchCommand, 20}, {TargetCommand, 12}, {MoveCommand, 43}, {TargetCommand, 13},
    {MoveCommand, 44}, {MoveCommand, 45}, {TargetCommand, 0}, {BranchCommand, 21},
    {TargetCommand, 12}, {MoveCommand, 46}, {MoveCommand, 47}, {TargetCommand, 0},
    // 112
    {BranchCommand, 11}, {MoveCommand, 48}, {TargetCommand, 0}, {BranchCommand, 10},
    {MoveCommand, 49}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 50},
    {TargetCommand, 0}, {BranchCommand, 0}, {BranchCommand, 1}, {MoveCommand, 51},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 52}, {MoveCommand, 53},
    // 128
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 54}, {TargetCommand, 0},
    {BranchCommand, 0}, {BranchCommand, 1}, {MoveCommand, 55}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 56}, {BranchCommand, 4}, {BranchCommand, 5},
    {MoveCommand, 57}, {BranchCommand, 6}, {MoveCommand, 58}, {TargetCommand, 0},
    // 144
    {BranchCommand, 0}, {BranchCommand, 1}, {MoveCommand, 59}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 60}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 61}, {BranchCommand, 4}, {BranchCommand, 5},
};

static Move moves02[62] = {
    // 0
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 301, POINT_XZ(-204, 2111)},
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 339, POINT_XZ(-204, 2111)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, NoGroup, 250, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 2700, NoGroup, 260, POINT_XZ(-56, -69)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 357, POINT_XZ(2241, 2967)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 285, POINT_XZ(57, -15)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 363, POINT_XZ(57, -15)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 357, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 363, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 357, POINT_XZ(2491, 2983)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 363, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, NoGroup, 235, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 1200, NoGroup, 240, POINT_XZ(-71, -73)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 285, POINT_XZ(-48, -107)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 363, POINT_XZ(-48, -107)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 18, 0},
    {TowardLocation, 75, NoVariant, NoVariant, 75, 300, 0, 297, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 9, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 150, 210, 1, 297, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 210, 0, 348, 0},
    // 20
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 351, 22},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 18, POINT_XZ(1854, 3457)},
    {TowardPoint, 150, 10, NoVariant, 150, 1200, NoGroup, 18, POINT_XZ(1854, 3457)},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 351, 19},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 351, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 600, 2, 280, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 600, 2, 351, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 90, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 54, POINT_XZ(-27, -102)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 63, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 1, 81, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 187, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 179, POINT_XZ(-27, -102)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 171, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 1, 163, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 187, POINT_XZ(-3, -100)},
    {TowardPoint, 110, 11, NoVariant, 220, 440, 1, 313, POINT_XZ(-3, -100)},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 9, POINT_XZ(-3, -100)},
    {TowardPoint, 110, 11, NoVariant, 220, 440, 1, 342, POINT_XZ(-3, -100)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 3, 107, 0},
    // 40
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1200, NoGroup, 131, POINT_XZ(2, -114)},
    {TowardPoint, 75, NoVariant, NoVariant, 600, 2700, NoGroup, 139, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 3, 209, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1200, NoGroup, 223, POINT_XZ(2, -114)},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 2700, NoGroup, 216, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 3, 265, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1200, NoGroup, 275, POINT_XZ(2, -114)},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 351, 11},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 210, 0, 348, POINT_XZ(3087, 2236)},
    {TowardLocation, 200, NoVariant, NoVariant, 240, 450, 3, 339, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 300, 450, 0, 301, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 300, 450, 0, 339, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 147, 0},
    {TowardPoint, 200, NoVariant, NoVariant, 240, 450, 3, 339, POINT_XZ(4318, 2221)},
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 301, POINT_XZ(4318, 2221)},
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 339, POINT_XZ(4318, 2221)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 285, POINT_XZ(-19, -44)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 363, POINT_XZ(-19, -44)},
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 301, POINT_XZ(4636, 3180)},
    {TowardPoint, 200, NoVariant, NoVariant, 300, 450, 0, 339, POINT_XZ(4636, 3180)},
    // 60
    {TowardPoint, 200, NoVariant, NoVariant, 240, 450, 3, 339, POINT_XZ(4636, 3180)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 285, POINT_XZ(62, -74)},
};

static Branch branches02[22] = {
    // 0
    {305, 18}, {309, 9}, {255, 245}, {361, 147}, {336, 147}, {333, 18},
    {359, 147}, {230, 187}, {329, 45}, {325, 18}, {345, 18}, {289, 285},
    {293, 9}, {72, 18}, {45, 9}, {321, 147}, {317, 18}, {354, 147},
    {115, 155}, {123, 9}, {202, 195}, {270, 280},
};

static Target targets02[14] = {
    // 0
    {TowardLocation, NoVariant, 147, 0}, {TowardLocation, NoVariant, 90, 89},
    {TowardLocation, NoVariant, 90, 98}, {TowardLocation, NoVariant, 187, 0},
    {TowardLocation, NoVariant, 36, 0}, {TowardLocation, NoVariant, 0, 88},
    {TowardLocation, NoVariant, 27, 119}, {TowardLocation, NoVariant, 27, 0},
    // 8
    {TowardLocation, NoVariant, 90, 88}, {TowardLocation, NoVariant, 99, 119},
    {TowardLocation, NoVariant, 0, 90}, {TowardLocation, NoVariant, 27, 89},
    {TowardLocation, NoVariant, 90, 90}, {TowardLocation, NoVariant, 99, 89},
};

static ActionGroup groups02[4] = {
    {1, 0, 365}, {1, 0, 368}, {1, 0, 367}, {1, 0, 366},
};

static u8 actions02[4] = {
      9,
};

static u8 weights02[372] = {
    /*    0 */   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,
    /*   16 */   0,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /*   32 */   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,  60,   0,
    /*   48 */  40,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,  10,  90,   0,   0,   0,
    /*   64 */  70,   0,   0,   0,   0,   0,  30,   0,   0,  60,  40,   0,   0,   0,   0,   0,
    /*   80 */   0,   0,  35,   0,  15,  15,   0,  20,   0,  15,   0,   0,   0,   0, 100,   0,
    /*   96 */   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,  15,  25,   0,  40,  10,
    /*  112 */   0,  10,   0,  30,  30,  30,   0,   5,   0,   5,   0,  40,  25,   0,  35,   0,
    /*  128 */   0,   0,   0,   0,  55,   0,   0,   0,  30,  15,   0,   0,  50,   0,   0,  10,
    /*  144 */   0,   0,  40, 100,   0,   0,   0,   0,   0,   0,   0,  30,  50,   0,   0,  10,
    /*  160 */   0,  10,   0,   0,  35,  15,  15,   0,  20,   0,  15,   0,  40,  40,   0,   0,
    /*  176 */   0,  20,   0,   0,   0,   0,   0,  10,  90,   0,   0,   0,   0,   0, 100,   0,
    /*  192 */   0,   0,   0,  30,  50,   0,  10,   0,  10,   0,  30,  30,  30,   5,   0,   5,
    /*  208 */   0,  15,  25,  40,  10,   0,  10,   0,   0,  50,   0,  10,   0,   0,  40,   0,
    /*  224 */  55,   0,   0,  30,  15,   0,  25,  30,  30,  15,   0,  15,  25,  50,  10,   0,
    /*  240 */   0,  65,   0,   0,  35,  60,  30,   0,  10,   0,  40,  25,  20,  15,   0,  20,
    /*  256 */  30,  40,  10,   0,   0,  70,   0,   0,  30,  15,  30,  40,  15,   0,  30,  30,
    /*  272 */  30,  10,   0,   0,  60,   0,   0,  40,  30,  50,   0,  20,   0,  50,  50,   0,
    /*  288 */   0,  50,  35,  15,   0,  50,  35,   0,  15,   0,  55,  30,  15,  15,  50,   0,
    /*  304 */  35,  35,   0,  65,   0,  35,   0,   0,  65,   0,   0,  40,  60,   0,   0,  25,
    /*  320 */  75,   0,  25,   0,  75,   0,   0,  45,  55,   0,  35,  20,  45,  75,   0,  25,
    /*  336 */  75,  25,   0,  15,  50,  35,   0,  40,  60,  55,   0,  45,  15,  55,  30,  30,
    /*  352 */  50,  20,   0,  25,  75,  20,  80,  55,  45,  35,  65,  70,  30,   4,   2,   1,
    /*  368 */   5,
};

static s16 locations02[28] = {
    159, 134, 135, 136, 164, 163, 163, 164,  62,  97,  38, 117,  68, 138, 165, 131,
     94,  54,  91,  85, 141, 137,  51, 121, 158, 118,  61, 120,
};

// Slot 3, resident 3
static Rule rules03[62] = {
    // 0
    {CheckLocations, 0, 0x3D, 0, 1, 5, 24, 0},
    {CheckLocations, 0, 0x02, 0, 1, 5, 24, 5},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 23, 10},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 22, 13},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 22, 17},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 22, 17},
    {CheckLocations, 0, 0x02, 0, 1, 3, 22, 20},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 21, 23},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 21, 27},
    {CheckLocations, 0, 0x02, 0, 1, 4, 21, 31},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 20, 35},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 19, 40},
    {CheckLocations, 0, 0x02, 0, 1, 3, 19, 43},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 27, 46},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 27, 49},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 29, 51},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 29, 55},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 29, 58},
    {CheckLocations, 0, 0x02, 0, 1, 3, 29, 61},
    {CheckLocations, 0, 0x02, 0, 1, 4, 28, 64},
    // 20
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 26, 68},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 26, 72},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 26, 75},
    {CheckLocations, 0, 0x02, 0, 1, 3, 26, 78},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 5, 25, 81},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 18, 86},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 18, 89},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 4, 4, 0, 91},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 4, 3, 0, 95},
    {LocationFlag0 | CheckCondition, 1, 0x02, 0, 0, 4, 0, 98},
    {LocationFlag0 | CheckCondition, 1, 0x3C, 0, 0, 3, 0, 102},
    {LocationFlag0, 0, 0x3D, 0, 0, 3, 0, 105},
    {LocationFlag0, 0, 0x02, 0, 0, 3, 0, 108},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 9, 10, 111},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 8, 10, 120},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 11, 128},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 11, 132},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 8, 8, 135},
    {CheckLocations | CheckCondition, 1, 0x04, 0, 1, 7, 8, 143},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 8, 150},
    // 40
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 9, 155},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 9, 159},
    {LocationFlag1 | CheckCondition, 1, 0x02, 0, 0, 4, 0, 162},
    {LocationFlag1 | CheckCondition, 1, 0x3C, 0, 0, 4, 0, 166},
    {LocationFlag1, 0, 0x3D, 0, 0, 3, 0, 170},
    {LocationFlag1, 0, 0x02, 0, 0, 3, 0, 173},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 6, 176},
    {CheckLocations | CheckCondition, 1, 0x3E, 0, 1, 1, 6, 176},
    {CheckLocations, 0, 0x3D, 0, 1, 4, 13, 177},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 12, 181},
    {CheckLocations, 0, 0x02, 0, 1, 3, 12, 184},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 17, 187},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 17, 191},
    {CheckLocations, 0, 0x02, 0, 1, 3, 16, 195},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 15, 198},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 15, 201},
    {CheckLocations, 0, 0x3D, 0, 1, 3, 14, 203},
    {CheckLocations, 0, 0x02, 0, 1, 3, 14, 206},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 2, 4, 4, 209},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 2, 4, 4, 213},
    // 60
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 7, 217},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 7, 221},
};

static Command commands03[224] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {MoveCommand, 3}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 4}, {MoveCommand, 5}, {MoveCommand, 6}, {TargetCommand, 2},
    {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 2}, {BranchCommand, 3},
    // 16
    {BranchCommand, 4}, {MoveCommand, 8}, {TargetCommand, 2}, {BranchCommand, 5},
    {MoveCommand, 9}, {TargetCommand, 2}, {BranchCommand, 6}, {MoveCommand, 10},
    {TargetCommand, 2}, {BranchCommand, 7}, {BranchCommand, 8}, {MoveCommand, 11},
    {TargetCommand, 3}, {BranchCommand, 9}, {MoveCommand, 12}, {MoveCommand, 13},
    // 32
    {TargetCommand, 4}, {BranchCommand, 10}, {MoveCommand, 14}, {MoveCommand, 15},
    {TargetCommand, 2}, {BranchCommand, 11}, {TargetCommand, 5}, {MoveCommand, 16},
    {MoveCommand, 17}, {BranchCommand, 12}, {MoveCommand, 18}, {MoveCommand, 19},
    {BranchCommand, 13}, {MoveCommand, 20}, {MoveCommand, 21}, {BranchCommand, 14},
    // 48
    {BranchCommand, 15}, {MoveCommand, 22}, {BranchCommand, 14}, {MoveCommand, 23},
    {BranchCommand, 16}, {MoveCommand, 24}, {BranchCommand, 17}, {MoveCommand, 25},
    {BranchCommand, 18}, {MoveCommand, 26}, {MoveCommand, 27}, {BranchCommand, 12},
    {MoveCommand, 28}, {MoveCommand, 29}, {BranchCommand, 13}, {MoveCommand, 30},
    // 64
    {MoveCommand, 31}, {TargetCommand, 4}, {BranchCommand, 10}, {MoveCommand, 32},
    {MoveCommand, 33}, {BranchCommand, 16}, {MoveCommand, 34}, {BranchCommand, 17},
    {MoveCommand, 35}, {BranchCommand, 18}, {MoveCommand, 36}, {MoveCommand, 37},
    {BranchCommand, 12}, {MoveCommand, 38}, {MoveCommand, 39}, {BranchCommand, 13},
    // 80
    {MoveCommand, 40}, {MoveCommand, 41}, {TargetCommand, 2}, {BranchCommand, 19},
    {TargetCommand, 6}, {MoveCommand, 42}, {MoveCommand, 43}, {BranchCommand, 14},
    {BranchCommand, 15}, {MoveCommand, 44}, {BranchCommand, 14}, {MoveCommand, 45},
    {TargetCommand, 2}, {BranchCommand, 3}, {BranchCommand, 4}, {MoveCommand, 46},
    // 96
    {TargetCommand, 2}, {BranchCommand, 20}, {MoveCommand, 47}, {TargetCommand, 2},
    {BranchCommand, 3}, {BranchCommand, 4}, {MoveCommand, 48}, {TargetCommand, 2},
    {BranchCommand, 3}, {MoveCommand, 49}, {TargetCommand, 2}, {BranchCommand, 5},
    {MoveCommand, 50}, {TargetCommand, 2}, {BranchCommand, 6}, {MoveCommand, 51},
    // 112
    {TargetCommand, 7}, {BranchCommand, 21}, {BranchCommand, 22}, {TargetCommand, 8},
    {MoveCommand, 52}, {TargetCommand, 9}, {MoveCommand, 53}, {MoveCommand, 54},
    {MoveCommand, 55}, {TargetCommand, 10}, {BranchCommand, 21}, {TargetCommand, 11},
    {MoveCommand, 56}, {TargetCommand, 12}, {MoveCommand, 57}, {MoveCommand, 58},
    // 128
    {MoveCommand, 59}, {BranchCommand, 23}, {BranchCommand, 24}, {MoveCommand, 60},
    {MoveCommand, 61}, {BranchCommand, 25}, {MoveCommand, 62}, {MoveCommand, 63},
    {TargetCommand, 2}, {BranchCommand, 26}, {BranchCommand, 27}, {TargetCommand, 13},
    {MoveCommand, 64}, {TargetCommand, 14}, {MoveCommand, 65}, {MoveCommand, 66},
    // 144
    {TargetCommand, 2}, {BranchCommand, 28}, {TargetCommand, 15}, {MoveCommand, 67},
    {TargetCommand, 16}, {MoveCommand, 68}, {MoveCommand, 69}, {TargetCommand, 2},
    {BranchCommand, 29}, {TargetCommand, 15}, {MoveCommand, 70}, {MoveCommand, 71},
    {TargetCommand, 2}, {BranchCommand, 3}, {BranchCommand, 4}, {MoveCommand, 72},
    // 160
    {TargetCommand, 2}, {BranchCommand, 20}, {MoveCommand, 73}, {TargetCommand, 2},
    {BranchCommand, 7}, {BranchCommand, 8}, {MoveCommand, 74}, {TargetCommand, 3},
    {BranchCommand, 9}, {MoveCommand, 75}, {MoveCommand, 76}, {TargetCommand, 2},
    {BranchCommand, 30}, {MoveCommand, 77}, {TargetCommand, 2}, {BranchCommand, 31},
    // 176
    {MoveCommand, 78}, {MoveCommand, 79}, {TargetCommand, 17}, {BranchCommand, 32},
    {MoveCommand, 80}, {MoveCommand, 81}, {TargetCommand, 2}, {BranchCommand, 5},
    {MoveCommand, 82}, {TargetCommand, 2}, {BranchCommand, 6}, {MoveCommand, 83},
    {TargetCommand, 2}, {BranchCommand, 7}, {BranchCommand, 8}, {MoveCommand, 84},
    // 192
    {TargetCommand, 3}, {BranchCommand, 9}, {MoveCommand, 85}, {MoveCommand, 86},
    {TargetCommand, 2}, {BranchCommand, 31}, {MoveCommand, 87}, {BranchCommand, 33},
    {BranchCommand, 15}, {MoveCommand, 88}, {BranchCommand, 33}, {MoveCommand, 89},
    {TargetCommand, 2}, {BranchCommand, 30}, {MoveCommand, 90}, {TargetCommand, 2},
    // 208
    {BranchCommand, 31}, {MoveCommand, 91}, {TargetCommand, 2}, {BranchCommand, 7},
    {BranchCommand, 8}, {MoveCommand, 92}, {TargetCommand, 3}, {BranchCommand, 9},
    {MoveCommand, 93}, {MoveCommand, 94}, {BranchCommand, 14}, {BranchCommand, 15},
    {MoveCommand, 95}, {MoveCommand, 96}, {BranchCommand, 14}, {MoveCommand, 97},
};

static Move moves03[98] = {
    // 0
    {TowardPoint, 120, NoVariant, NoVariant, 120, 180, NoGroup, 335, POINT_XZ(-47, -80)},
    {TowardPoint, 180, 9, NoVariant, 180, 360, NoGroup, 330, POINT_XZ(-47, -80)},
    {TowardPoint, 220, 11, NoVariant, 220, 440, NoGroup, 325, POINT_XZ(-47, -80)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 310, POINT_XZ(-47, -80)},
    {TowardPoint, 255, 9, NoVariant, 270, 450, NoGroup, 300, POINT_XZ(-47, -80)},
    {TowardPoint, 110, 11, NoVariant, 111, 220, NoGroup, 295, POINT_XZ(-47, -80)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 552, 0},
    {TowardPoint, 100, NoVariant, NoVariant, 180, 600, 0, 255, POINT_XZ(29, -81)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 210, NoGroup, 510, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 600, NoGroup, 501, POINT_XZ(29, -81)},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 381, POINT_XZ(-204, 2111)},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 393, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 397, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 373, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, 9, NoVariant, 440, 660, NoGroup, 365, POINT_XZ(-204, 2111)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 240, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1800, NoGroup, 245, POINT_XZ(-56, -69)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 522, POINT_XZ(2241, 2967)},
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 516, POINT_XZ(2241, 2967)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 528, POINT_XZ(2241, 2967)},
    // 20
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 537, POINT_XZ(2241, 2967)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 546, POINT_XZ(57, -15)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 353, POINT_XZ(57, -15)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 1, 429, POINT_XZ(2266, 2986)},
    {TowardPoint, 150, 9, NoVariant, 180, 600, NoGroup, 437, POINT_XZ(2266, 2986)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 1, 534, POINT_XZ(2266, 2986)},
    {TowardPoint, 180, 9, NoVariant, 180, 600, NoGroup, 525, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 522, POINT_XZ(2266, 2986)},
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 516, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 528, POINT_XZ(2266, 2986)},
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 537, POINT_XZ(2266, 2986)},
    {TowardLocation, 255, NoVariant, NoVariant, 450, 900, NoGroup, 373, 0},
    {TowardLocation, 255, 9, NoVariant, 440, 660, NoGroup, 365, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 1, 429, POINT_XZ(2491, 2983)},
    {TowardPoint, 150, 9, NoVariant, 180, 600, NoGroup, 437, POINT_XZ(2491, 2983)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 1, 534, POINT_XZ(2491, 2983)},
    {TowardPoint, 180, 9, NoVariant, 180, 600, NoGroup, 525, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 522, POINT_XZ(2491, 2983)},
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 516, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 528, POINT_XZ(2491, 2983)},
    // 40
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 537, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 280, 0},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 230, POINT_XZ(-71, -73)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 546, POINT_XZ(-48, -107)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 450, NoGroup, 353, POINT_XZ(-48, -107)},
    {TowardLocation, 100, NoVariant, NoVariant, 120, 180, 1, 413, 0},
    {TowardLocation, 100, NoVariant, NoVariant, 120, 180, 1, 495, 0},
    {TowardLocation, 100, NoVariant, NoVariant, 180, 600, 0, 255, 0},
    {TowardLocation, 100, NoVariant, NoVariant, 180, 600, 0, 543, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 210, NoGroup, 510, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 501, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 90, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 72, POINT_XZ(-27, -102)},
    {TowardPoint, 150, NoVariant, NoVariant, 180, 210, NoGroup, 0, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 0, 9, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 115, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 107, POINT_XZ(-27, -102)},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 210, NoGroup, 147, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 0, 139, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 115, POINT_XZ(-3, -100)},
    // 60
    {TowardPoint, 255, 11, NoVariant, 330, 550, NoGroup, 445, POINT_XZ(-3, -100)},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 36, POINT_XZ(-3, -100)},
    {TowardPoint, 255, 11, NoVariant, 330, 550, NoGroup, 507, POINT_XZ(-3, -100)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 123, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 2700, NoGroup, 131, POINT_XZ(2, -114)},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1800, NoGroup, 171, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 195, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 2700, NoGroup, 223, POINT_XZ(2, -114)},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1800, NoGroup, 209, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 265, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 2700, NoGroup, 275, POINT_XZ(2, -114)},
    {TowardPoint, 100, NoVariant, NoVariant, 120, 180, 1, 413, POINT_XZ(3087, 2236)},
    {TowardPoint, 100, NoVariant, NoVariant, 120, 180, 1, 495, POINT_XZ(3087, 2236)},
    {TowardLocation, 120, NoVariant, NoVariant, 180, 600, 0, 381, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 180, 600, 0, 393, 0},
    {TowardLocation, 240, 9, NoVariant, 240, 600, NoGroup, 397, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 900, NoGroup, 480, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 450, 900, NoGroup, 474, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 187, 0},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 461, 0},
    // 80
    {TowardLocation, 220, 9, NoVariant, 220, 550, NoGroup, 457, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 210, NoGroup, 510, 4},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 501, 4},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 381, POINT_XZ(4318, 2221)},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 393, POINT_XZ(4318, 2221)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 397, POINT_XZ(4318, 2221)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 474, POINT_XZ(1287, 1726)},
    {TowardPoint, 100, NoVariant, NoVariant, 240, 900, 1, 483, POINT_XZ(-19, -44)},
    {TowardPoint, 100, NoVariant, NoVariant, 240, 900, 1, 474, POINT_XZ(-19, -44)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 480, POINT_XZ(4636, 3180)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 474, POINT_XZ(4636, 3180)},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 381, POINT_XZ(4636, 3180)},
    {TowardPoint, 120, NoVariant, NoVariant, 180, 600, 0, 393, POINT_XZ(4636, 3180)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 397, POINT_XZ(4636, 3180)},
    {TowardPoint, 100, NoVariant, NoVariant, 150, 450, 2, 417, POINT_XZ(62, -74)},
    {TowardPoint, 240, 9, NoVariant, 220, 550, NoGroup, 357, POINT_XZ(62, -74)},
    {TowardPoint, 100, NoVariant, NoVariant, 150, 450, 2, 468, POINT_XZ(62, -74)},
    {TowardPoint, 220, 9, NoVariant, 220, 550, NoGroup, 465, POINT_XZ(62, -74)},
};

static Branch branches03[34] = {
    // 0
    {340, 315}, {305, 285}, {549, 187}, {349, 353}, {345, 36}, {489, 187},
    {498, 187}, {385, 27}, {377, 36}, {401, 409}, {369, 357}, {235, 260},
    {519, 513}, {540, 425}, {421, 187}, {425, 27}, {441, 187}, {433, 27},
    {531, 187}, {250, 115}, {492, 27}, {81, 27}, {63, 36}, {453, 187},
    // 24
    {449, 27}, {504, 187}, {155, 179}, {163, 36}, {202, 216}, {270, 255},
    {477, 187}, {471, 187}, {437, 115}, {486, 187},
};

static Target targets03[18] = {
    // 0
    {TowardLocation, NoVariant, 320, 0}, {TowardLocation, NoVariant, 290, 0},
    {TowardLocation, NoVariant, 187, 0}, {TowardLocation, NoVariant, 405, 0},
    {TowardLocation, NoVariant, 361, 0}, {TowardLocation, NoVariant, 90, 89},
    {TowardLocation, NoVariant, 90, 98}, {TowardLocation, NoVariant, 18, 0},
    // 8
    {TowardLocation, NoVariant, 45, 88}, {TowardLocation, NoVariant, 54, 119},
    {TowardLocation, NoVariant, 54, 0}, {TowardLocation, NoVariant, 90, 88},
    {TowardLocation, NoVariant, 99, 119}, {TowardLocation, NoVariant, 45, 90},
    {TowardLocation, NoVariant, 54, 89}, {TowardLocation, NoVariant, 90, 90},
    // 16
    {TowardLocation, NoVariant, 99, 89}, {TowardLocation, NoVariant, 389, 0},
};

static ActionGroup groups03[3] = {
    {1, 0, 123}, {1, 0, 235}, {1, 0, 335},
};

static u8 actions03[4] = {
     13,
};

static u8 weights03[556] = {
    /*    0 */   0,  70,   0,   0,   0,   0,   0,  30,   0,   0,  35,   0,  15,  15,   0,  20,
    /*   16 */   0,  15,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0, 100,   0,   0,   0,
    /*   32 */   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /*   48 */   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,
    /*   64 */  60,   0,  40,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,  10,  90,   0,
    /*   80 */   0,   0,  60,  40,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,
    /*   96 */   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,  10,
    /*  112 */  90,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,  15,  25,   0,  40,  10,
    /*  128 */   0,  10,   0,   0,  55,   0,   0,   0,  30,  15,   0,   0,  35,  15,  15,   0,
    /*  144 */  20,   0,  15,   0,  40,  40,   0,   0,   0,  20,   0,  30,  30,  30,   0,   5,
    /*  160 */   0,   5,   0,  40,  25,   0,  35,   0,   0,   0,   0,   0,  50,   0,   0,  10,
    /*  176 */   0,   0,  40,  30,  50,   0,   0,  10,   0,  10,   0, 100,   0,   0,   0,   0,
    /*  192 */   0,   0,   0,  15,  25,  40,  10,   0,  10,   0,  30,  30,  30,   5,   0,   5,
    /*  208 */   0,   0,  50,   0,  10,   0,   0,  40,  30,  50,   0,  10,   0,  10,   0,   0,
    /*  224 */  55,   0,   0,  30,  15,   0,   0,  65,   0,   0,  35,  20,  30,  40,  10,   0,
    /*  240 */  40,  25,  20,  15,   0,   0,  70,   0,   0,  30,  25,  30,  30,  15,   0,  30,
    /*  256 */  50,   0,  20,   0,  60,  30,   0,  10,   0,  15,  30,  40,  15,   0,  30,  30,
    /*  272 */  30,  10,   0,   0,  60,   0,   0,  40,  15,  25,  50,  10,   0,  40,   0,   0,
    /*  288 */   0,  60,  35,   0,   0,   0,  65,  50,  20,  10,   0,  20,  70,   0,  10,  20,
    /*  304 */   0,  45,  20,   5,   0,  30,  30,  10,  10,  30,  20,  20,   0,   0,  60,  20,
    /*  320 */  15,   0,   0,  40,  45,  30,  20,  30,   0,  20,  25,  15,  40,  20,   0,  10,
    /*  336 */  10,  40,  25,  15,   0,  20,  35,  30,  15,  50,  35,   0,  15,  50,  35,  15,
    /*  352 */   0,  50,  50,   0,   0,  60,   0,   0,  40,  75,   0,   0,  25,  60,  20,   0,
    /*  368 */  20,  20,  40,   0,  40,  50,  25,   0,  25,  35,   0,   0,  65,  15,  50,   0,
    /*  384 */  35,  35,   0,  65,   0,  25,   0,   0,  75,  15,  35,  25,  25,  35,  40,   0,
    /*  400 */  25,  25,  30,  20,  25,  70,   0,   0,  30,  35,  25,   0,  40,  30,  40,   0,
    /*  416 */  30,  30,   0,  30,  40,  75,  25,   0,   0,  75,   0,  25,   0,  25,   0,  30,
    /*  432 */  45,  50,   0,   0,  50,  20,  20,  20,  40,  35,  65,   0,   0,   0,   0,  40,
    /*  448 */  60,   0,   0,  25,  75,   0,  25,   0,  75,  25,  45,  30,   0,  20,   0,  25,
    /*  464 */  55,  60,   0,  40,  30,  30,  40,  20,  80,   0,  70,  30,   0,  20,  45,  35,
    /*  480 */  25,  55,  20,  40,  30,  30,  55,  45,   0,  15,  25,  60,  55,   0,  45,  15,
    /*  496 */  55,  30,  65,  30,   5,  70,  20,  10,   0,  25,  75,   0,  40,  60,  20,  50,
    /*  512 */  30,  25,   0,  75,  40,  25,  35,  25,  30,  45,  20,  20,  60,  35,  20,  45,
    /*  528 */  30,  20,  50,  35,  50,  15,  35,  45,  20,  70,  10,  20,  45,  20,  35,  30,
    /*  544 */  50,  20,  50,   0,  50,  35,  40,  25,  45,  35,  20,
};

static s16 locations03[30] = {
    159, 134, 135, 136, 163, 164, 165,  97,  38, 131,  62, 117,  76, 146, 164,  94,
    139, 138, 118,  85,  60, 141,  47,  74,  75,  61, 120,  91, 160, 121,
};

// Slot 4, resident 4
static Rule rules04[74] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 38, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 39, 3},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 39, 6},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 39, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 37, 10},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 5, 37, 14},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 37, 10},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 32, 19},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 33, 24},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 33, 27},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 35, 29},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 35, 31},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 35, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 36, 34},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 36, 36},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 36, 34},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 5, 44, 39},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 45, 44},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 45, 47},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 4, 4, 5, 49},
    // 20
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 3, 3, 9, 53},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 46, 56},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 47, 59},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 48, 62},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 49, 65},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 43, 68},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 40, 71},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 74},
    {LocationFlag0 | CheckCondition, 1, 0x02, 0, 0, 4, 0, 77},
    {LocationFlag0 | CheckCondition, 1, 0x3C, 0, 0, 3, 0, 81},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 9, 41, 84},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 8, 41, 93},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 42, 101},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 42, 105},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 8, 34, 108},
    {CheckLocations | CheckCondition, 1, 0x04, 0, 1, 7, 34, 116},
    {CheckLocations | CheckCondition, 1, 0x38, 0, 1, 5, 34, 123},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 20, 128},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 20, 128},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 19, 131},
    // 40
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 19, 135},
    {CheckLocations, 0, 0x3F, 0, 3, 4, 12, 138},
    {LocationFlag1 | CheckCondition, 1, 0x02, 0, 0, 5, 0, 142},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 3, 4, 12, 138},
    {CheckLocations, 0, 0x3F, 0, 4, 3, 0, 147},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 5, 4, 0, 150},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 4, 3, 0, 147},
    {LocationFlag1, 0, 0x3F, 0, 0, 4, 0, 154},
    {LocationFlag1 | CheckCondition, 1, 0x3C, 0, 4, 4, 0, 154},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 24, 158},
    {CheckLocations | CheckCondition, 1, 0x3F, 0, 1, 1, 24, 158},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 23, 159},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 22, 162},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 22, 165},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 22, 162},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 28, 169},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 28, 172},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 28, 169},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 3, 25, 176},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 2, 25, 179},
    // 60
    {CheckLocations, 0, 0x3F, 0, 1, 4, 31, 181},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 31, 181},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 30, 185},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 30, 185},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 29, 189},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 29, 189},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 26, 193},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 4, 26, 193},
    {CheckLocations, 0, 0x3F, 0, 2, 4, 15, 197},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 2, 5, 17, 201},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 2, 4, 17, 197},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 27, 206},
    {CheckLocations | CheckCondition, 1, 0x02, 0, 1, 4, 21, 209},
    {CheckLocations | CheckCondition, 1, 0x3C, 0, 1, 3, 21, 213},
};

static Command commands04[216] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 2}, {TargetCommand, 0},
    {BranchCommand, 1}, {BranchCommand, 2}, {MoveCommand, 3}, {TargetCommand, 1},
    {BranchCommand, 3}, {MoveCommand, 4}, {MoveCommand, 5}, {TargetCommand, 0},
    // 16
    {BranchCommand, 4}, {BranchCommand, 5}, {MoveCommand, 6}, {MoveCommand, 7},
    {TargetCommand, 0}, {BranchCommand, 6}, {TargetCommand, 2}, {MoveCommand, 8},
    {MoveCommand, 9}, {BranchCommand, 7}, {BranchCommand, 8}, {MoveCommand, 10},
    {BranchCommand, 7}, {MoveCommand, 11}, {BranchCommand, 9}, {MoveCommand, 12},
    // 32
    {BranchCommand, 9}, {BranchCommand, 10}, {MoveCommand, 13}, {BranchCommand, 9},
    {MoveCommand, 14}, {BranchCommand, 9}, {BranchCommand, 10}, {MoveCommand, 15},
    {TargetCommand, 0}, {BranchCommand, 11}, {TargetCommand, 3}, {MoveCommand, 16},
    {MoveCommand, 17}, {BranchCommand, 7}, {BranchCommand, 8}, {MoveCommand, 18},
    // 48
    {BranchCommand, 7}, {MoveCommand, 19}, {TargetCommand, 0}, {BranchCommand, 1},
    {BranchCommand, 2}, {MoveCommand, 20}, {TargetCommand, 0}, {BranchCommand, 12},
    {MoveCommand, 21}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 22},
    {TargetCommand, 0}, {BranchCommand, 13}, {MoveCommand, 23}, {TargetCommand, 0},
    // 64
    {BranchCommand, 0}, {MoveCommand, 24}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 25}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 26},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 27}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 28}, {TargetCommand, 0}, {BranchCommand, 1},
    // 80
    {BranchCommand, 2}, {MoveCommand, 29}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 30}, {TargetCommand, 4}, {BranchCommand, 14}, {BranchCommand, 15},
    {TargetCommand, 5}, {MoveCommand, 31}, {TargetCommand, 6}, {MoveCommand, 32},
    {MoveCommand, 33}, {MoveCommand, 34}, {TargetCommand, 7}, {BranchCommand, 14},
    // 96
    {TargetCommand, 8}, {MoveCommand, 35}, {TargetCommand, 9}, {MoveCommand, 36},
    {MoveCommand, 37}, {MoveCommand, 38}, {BranchCommand, 16}, {BranchCommand, 17},
    {MoveCommand, 39}, {MoveCommand, 40}, {BranchCommand, 18}, {MoveCommand, 41},
    {MoveCommand, 42}, {TargetCommand, 0}, {BranchCommand, 19}, {BranchCommand, 20},
    // 112
    {TargetCommand, 10}, {MoveCommand, 43}, {TargetCommand, 11}, {MoveCommand, 44},
    {MoveCommand, 45}, {TargetCommand, 0}, {BranchCommand, 21}, {TargetCommand, 12},
    {MoveCommand, 46}, {TargetCommand, 13}, {MoveCommand, 47}, {MoveCommand, 48},
    {TargetCommand, 0}, {BranchCommand, 22}, {TargetCommand, 12}, {MoveCommand, 49},
    // 128
    {MoveCommand, 50}, {TargetCommand, 0}, {BranchCommand, 13}, {MoveCommand, 51},
    {TargetCommand, 0}, {BranchCommand, 1}, {BranchCommand, 2}, {MoveCommand, 52},
    {TargetCommand, 0}, {BranchCommand, 12}, {MoveCommand, 53}, {TargetCommand, 14},
    {BranchCommand, 23}, {MoveCommand, 54}, {MoveCommand, 55}, {TargetCommand, 0},
    // 144
    {BranchCommand, 4}, {BranchCommand, 5}, {MoveCommand, 56}, {MoveCommand, 57},
    {TargetCommand, 0}, {BranchCommand, 13}, {MoveCommand, 58}, {TargetCommand, 0},
    {BranchCommand, 24}, {BranchCommand, 25}, {MoveCommand, 59}, {TargetCommand, 1},
    {BranchCommand, 3}, {MoveCommand, 60}, {MoveCommand, 61}, {MoveCommand, 62},
    // 160
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 63}, {TargetCommand, 0},
    {BranchCommand, 13}, {MoveCommand, 64}, {TargetCommand, 0}, {BranchCommand, 24},
    {BranchCommand, 25}, {MoveCommand, 65}, {TargetCommand, 0}, {BranchCommand, 13},
    {MoveCommand, 66}, {TargetCommand, 0}, {BranchCommand, 24}, {BranchCommand, 25},
    // 176
    {MoveCommand, 67}, {BranchCommand, 26}, {BranchCommand, 8}, {MoveCommand, 68},
    {BranchCommand, 26}, {MoveCommand, 69}, {TargetCommand, 1}, {BranchCommand, 3},
    {MoveCommand, 70}, {MoveCommand, 71}, {TargetCommand, 1}, {BranchCommand, 3},
    {MoveCommand, 72}, {MoveCommand, 73}, {TargetCommand, 1}, {BranchCommand, 3},
    // 192
    {MoveCommand, 74}, {MoveCommand, 75}, {TargetCommand, 1}, {BranchCommand, 3},
    {MoveCommand, 76}, {MoveCommand, 77}, {TargetCommand, 14}, {BranchCommand, 23},
    {MoveCommand, 78}, {MoveCommand, 79}, {TargetCommand, 0}, {BranchCommand, 4},
    {BranchCommand, 5}, {MoveCommand, 80}, {MoveCommand, 81}, {TargetCommand, 0},
    // 208
    {BranchCommand, 13}, {MoveCommand, 82}, {BranchCommand, 7}, {BranchCommand, 8},
    {MoveCommand, 83}, {MoveCommand, 84}, {BranchCommand, 7}, {MoveCommand, 85},
};

static Move moves04[86] = {
    // 0
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 23},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 450, 0, 413, POINT_XZ(29, -81)},
    {TowardPoint, 150, NoVariant, NoVariant, 180, 600, 0, 245, POINT_XZ(29, -81)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 1, 310, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 334, POINT_XZ(-204, 2111)},
    {TowardPoint, 200, NoVariant, NoVariant, 150, 450, 0, 250, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 255, POINT_XZ(-204, 2111)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 280, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1200, NoGroup, 300, POINT_XZ(-56, -69)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 398, POINT_XZ(57, -15)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 350, POINT_XZ(57, -15)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 416, POINT_XZ(2266, 2986)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 425, POINT_XZ(2266, 2986)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 416, POINT_XZ(2491, 2983)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 425, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 295, 0},
    {TowardPoint, 255, 9, NoVariant, 300, 1200, NoGroup, 275, POINT_XZ(-71, -73)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 398, POINT_XZ(-48, -107)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 350, POINT_XZ(-48, -107)},
    {TowardLocation, 100, NoVariant, NoVariant, 150, 210, 0, 346, 0},
    // 20
    {TowardLocation, 100, NoVariant, NoVariant, 150, 210, 0, 431, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 22},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 404, POINT_XZ(1854, 3457)},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 19},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 33},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 28},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 450, 0, 413, POINT_XZ(39, -68)},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 600, 0, 245, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 600, 0, 422, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 18, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 54, POINT_XZ(-27, -102)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 180, NoGroup, 36, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 0, 45, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 179, 0},
    {TowardPoint, 90, 10, NoVariant, 90, 120, NoGroup, 187, POINT_XZ(-27, -102)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 180, NoGroup, 163, POINT_XZ(22, -100)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 240, 0, 171, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 179, POINT_XZ(-3, -100)},
    {TowardPoint, 220, 11, NoVariant, 220, 330, NoGroup, 366, POINT_XZ(-3, -100)},
    // 40
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 63, POINT_XZ(-3, -100)},
    {TowardPoint, 220, 11, NoVariant, 220, 330, NoGroup, 434, POINT_XZ(-3, -100)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 155, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 2700, NoGroup, 139, POINT_XZ(2, -114)},
    {TowardPoint, 75, NoVariant, NoVariant, 600, 1200, NoGroup, 115, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 223, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 2700, NoGroup, 202, POINT_XZ(2, -114)},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1200, NoGroup, 195, POINT_XZ(-56, -69)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 450, 0, 270, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 2700, NoGroup, 265, POINT_XZ(2, -114)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 404, POINT_XZ(2244, 1684)},
    {TowardPoint, 100, NoVariant, NoVariant, 150, 210, 0, 346, POINT_XZ(3087, 2236)},
    {TowardPoint, 100, NoVariant, NoVariant, 150, 210, 0, 431, POINT_XZ(3087, 2236)},
    {TowardLocation, 150, NoVariant, NoVariant, 210, 450, 0, 370, 0},
    {TowardLocation, 255, 9, NoVariant, 300, 1200, NoGroup, 334, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 150, 450, 0, 250, 0},
    {TowardLocation, 240, 9, NoVariant, 240, 600, NoGroup, 230, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 600, 0, 404, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 150, 450, 0, 362, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 600, 1, 310, 0},
    // 60
    {TowardLocation, 240, 9, NoVariant, 240, 600, NoGroup, 334, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 99, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 0, 413, 4},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 404, POINT_XZ(4318, 2221)},
    {TowardPoint, 200, NoVariant, NoVariant, 150, 450, 0, 362, POINT_XZ(4318, 2221)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 404, POINT_XZ(1287, 1726)},
    {TowardPoint, 200, NoVariant, NoVariant, 150, 450, 0, 362, POINT_XZ(1287, 1726)},
    {TowardPoint, 180, NoVariant, NoVariant, 240, 900, 0, 419, POINT_XZ(-19, -44)},
    {TowardPoint, 180, NoVariant, NoVariant, 240, 900, 0, 440, POINT_XZ(-19, -44)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 300, 600, 1, 310, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 240, 9, NoVariant, 240, 600, NoGroup, 334, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 300, 600, 1, 310, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 240, 9, NoVariant, 240, 600, NoGroup, 334, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 300, 600, 1, 310, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 240, 9, NoVariant, 240, 600, NoGroup, 334, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 300, 600, 1, 310, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 240, 9, NoVariant, 240, 600, NoGroup, 334, POINT_XZ(1815, 2101)},
    {TowardPoint, 150, NoVariant, NoVariant, 210, 450, 0, 370, POINT_XZ(4636, 3180)},
    {TowardPoint, 255, 9, NoVariant, 300, 1200, NoGroup, 334, POINT_XZ(4636, 3180)},
    {TowardPoint, 200, NoVariant, NoVariant, 150, 450, 0, 250, POINT_XZ(4636, 3180)},
    // 80
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 255, POINT_XZ(4636, 3180)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 600, 0, 404, POINT_XZ(2294, 1243)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 382, POINT_XZ(62, -74)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 394, POINT_XZ(62, -74)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 0, 401, POINT_XZ(62, -74)},
    {TowardPoint, 240, 9, NoVariant, 240, 600, NoGroup, 398, POINT_XZ(62, -74)},
};

static Branch branches04[27] = {
    // 0
    {410, 386}, {326, 350}, {354, 63}, {338, 318}, {240, 9}, {235, 63},
    {285, 305}, {386, 99}, {390, 9}, {428, 99}, {398, 9}, {290, 179},
    {425, 9}, {407, 350}, {0, 9}, {27, 63}, {314, 99}, {322, 9},
    {437, 99}, {123, 107}, {131, 63}, {216, 209}, {260, 245}, {374, 314},
    // 24
    {358, 9}, {342, 63}, {416, 99},
};

static Target targets04[15] = {
    // 0
    {TowardLocation, NoVariant, 99, 0}, {TowardLocation, NoVariant, 330, 0},
    {TowardLocation, NoVariant, 18, 89}, {TowardLocation, NoVariant, 18, 98},
    {TowardLocation, NoVariant, 90, 0}, {TowardLocation, NoVariant, 72, 88},
    {TowardLocation, NoVariant, 81, 119}, {TowardLocation, NoVariant, 81, 0},
    // 8
    {TowardLocation, NoVariant, 18, 88}, {TowardLocation, NoVariant, 147, 119},
    {TowardLocation, NoVariant, 72, 90}, {TowardLocation, NoVariant, 81, 89},
    {TowardLocation, NoVariant, 18, 90}, {TowardLocation, NoVariant, 147, 89},
    {TowardLocation, NoVariant, 378, 0},
};

static ActionGroup groups04[2] = {
    {1, 0, 285}, {1, 0, 255},
};

static u8 actions04[4] = {
      8,
};

static u8 weights04[444] = {
    /*    0 */   0,  60,  40,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,
    /*   16 */   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,  60,   0,  40,   0,
    /*   32 */   0,   0,   0,   0,   0,  70,   0,   0,   0,   0,   0,  30,   0,   0,  35,   0,
    /*   48 */  15,  15,   0,  20,   0,  15,   0,   0,   0,   0,   0,  10,  90,   0,   0,   0,
    /*   64 */   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,
    /*   80 */   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,
    /*   96 */   0,   0, 100, 100,   0,   0,   0,   0,   0,   0,   0,  30,  50,   0,   0,  10,
    /*  112 */   0,  10,   0,   0,  50,   0,   0,  10,   0,   0,  40,  30,  30,  30,   0,   5,
    /*  128 */   0,   5,   0,  40,  25,   0,  35,   0,   0,   0,   0,   0,  55,   0,   0,   0,
    /*  144 */  30,  15,   0,   0,   0,   0,   0,   0,   0, 100,   0,  15,  25,   0,  40,  10,
    /*  160 */   0,  10,   0,   0,  40,  40,   0,   0,   0,  20,   0,   0,  35,  15,  15,   0,
    /*  176 */  20,   0,  15,   0,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,  10,
    /*  192 */  90,   0,   0,   0,  50,   0,  10,   0,   0,  40,   0,  55,   0,   0,  30,  15,
    /*  208 */   0,  30,  50,   0,  10,   0,  10,   0,  30,  30,  30,   5,   0,   5,   0,  15,
    /*  224 */  25,  40,  10,   0,  10,   0,  30,  20,   0,   0,  50,  35,   0,   0,  45,  20,
    /*  240 */  35,   0,  45,   0,  20,  30,  50,   0,  20,   0,  15,  20,   0,  35,  30,  25,
    /*  256 */  25,   0,   0,  50,  30,  30,  30,  10,   0,   0,  60,   0,   0,  40,  15,  30,
    /*  272 */  40,  15,   0,   0,  65,   0,   0,  35,  40,  25,  20,  15,   0,  20,  30,  40,
    /*  288 */  10,   0,  25,  30,  30,  15,   0,  15,  25,  50,  10,   0,   0,  70,   0,   0,
    /*  304 */  30,  60,  30,   0,  10,   0,  25,  45,  10,  20,   0,  25,   0,  75,  35,  25,
    /*  320 */   0,  40,   0,   0,  25,  75,  50,  35,  15,   0,  70,   0,   0,  30,  40,  60,
    /*  336 */   0,   0,  30,  50,   5,  15,  35,   0,   0,  65,  30,  40,   0,  30,  50,  50,
    /*  352 */   0,   0,  50,  35,   0,  15,  35,   0,  65,   0,  15,  50,   0,  35,   0,   0,
    /*  368 */  40,  60,  20,  45,  10,  25,  25,  40,   5,  30,  40,   0,   0,  60,  30,   0,
    /*  384 */  30,  40,  75,  25,   0,   0,  75,   0,  25,   0,  50,   0,   0,  50,  50,   0,
    /*  400 */  50,  30,  30,  40,  55,  35,  10,  35,  50,  15,  55,  40,   5,  35,  55,  10,
    /*  416 */  55,  45,   0,  40,  30,  30,  30,  50,  20,  55,   0,  45,  35,  65,   0,  15,
    /*  432 */  55,  30,   0,  40,  60,   0,  25,  75,  70,  30,
};

static s16 locations04[50] = {
    // 0
    158, 159, 148, 161, 152, 159, 134, 135, 136, 134, 135, 136, 147, 150, 149, 164,
    163, 163, 164, 131, 152,  97, 138,  76, 165,  94, 145, 166, 139, 144, 143, 142,
     60,  91,  38, 121, 120, 141,  49,  47,  70,  62, 117,  73,  61, 118,  51, 137,
     54,  44,
};

// Slot 5, resident 5
static Rule rules05[13] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 0},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 11, 3},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 10, 5},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 3, 7},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 9, 9},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 8, 11},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 7, 13},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 6, 15},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 5, 17},
    {CheckLocations, 0, 0x3F, 1, 1, 2, 4, 19},
    {CheckLocations | LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 1, 3, 3, 21},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 24},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 27},
};

static Command commands05[30] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 2}, {BranchCommand, 1}, {MoveCommand, 3},
    {BranchCommand, 1}, {MoveCommand, 4}, {BranchCommand, 1}, {MoveCommand, 5},
    {BranchCommand, 1}, {MoveCommand, 6}, {BranchCommand, 1}, {MoveCommand, 7},
    // 16
    {BranchCommand, 1}, {MoveCommand, 8}, {BranchCommand, 1}, {MoveCommand, 9},
    {BranchCommand, 1}, {MoveCommand, 10}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 11}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 12},
    {TargetCommand, 0}, {BranchCommand, 0},
};

static Move moves05[13] = {
    // 0
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 0, POINT_XZ(29, -81)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(-204, 2111)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(2266, 2986)},
    {TowardPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(2250, 1562)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(2491, 2983)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 210, 300, 0, 9, POINT_XZ(2294, 1243)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 300, NoGroup, 0, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 0, POINT_XZ(4318, 2221)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 0, POINT_XZ(4636, 3180)},
};

static Branch branches05[2] = {
    {3, 6}, {11, 6},
};

static Target targets05[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static ActionGroup groups05[1] = {
    {1, 0, 11},
};

static u8 actions05[4] = {
      4,
};

static u8 weights05[16] = {
     55,  30,  15,  75,   0,  25, 100,   0,   0,  25,  75,  80,  20,
};

static s16 locations05[14] = {
    164, 163, 138,  83, 166, 120, 145, 144, 143, 142, 121, 141,  47,
};

// Slot 6, resident 6
static Rule rules06[12] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 8, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 7, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 6, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 9, 16},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 21},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 1, 3, 3, 24},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 2, 27},
    {CheckLocations | LocationFlag1, 0, 0x3F, 0, 1, 4, 0, 31},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 1, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 0, 36},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 4, 31},
};

static Command commands06[38] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {TargetCommand, 1},
    {MoveCommand, 1}, {TargetCommand, 2}, {BranchCommand, 1}, {MoveCommand, 2},
    {TargetCommand, 3}, {BranchCommand, 2}, {MoveCommand, 3}, {MoveCommand, 4},
    {MoveCommand, 5}, {TargetCommand, 0}, {BranchCommand, 0}, {TargetCommand, 1},
    // 16
    {MoveCommand, 6}, {TargetCommand, 4}, {BranchCommand, 3}, {MoveCommand, 7},
    {TargetCommand, 5}, {MoveCommand, 8}, {TargetCommand, 2}, {BranchCommand, 4},
    {MoveCommand, 9}, {TargetCommand, 2}, {BranchCommand, 4}, {MoveCommand, 10},
    {TargetCommand, 0}, {BranchCommand, 0}, {TargetCommand, 1}, {MoveCommand, 11},
    // 32
    {TargetCommand, 0}, {BranchCommand, 0}, {TargetCommand, 1}, {MoveCommand, 12},
    {MoveCommand, 13}, {MoveCommand, 14},
};

static Move moves06[15] = {
    // 0
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 63, POINT_XZ(1298, 931)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 87, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 50, POINT_XZ(-204, 2111)},
    {TowardLocation, 255, 7, NoVariant, 300, 600, NoGroup, 35, 0},
    {TowardPoint, 30, 8, NoVariant, 30, 90, NoGroup, 30, POINT_XZ(-204, 2111)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 63, POINT_XZ(2266, 2986)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 300, NoGroup, 25, 0},
    {TowardLocation, 255, 7, NoVariant, 300, 900, NoGroup, 10, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 300, NoGroup, 81, 23},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 300, NoGroup, 81, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 300, NoGroup, 63, POINT_XZ(2244, 1684)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 300, NoGroup, 63, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 93, 0},
    {TowardPoint, 15, NoVariant, NoVariant, 15, 30, NoGroup, 30, POINT_XZ(4289, 3349)},
    {TowardPoint, 255, 8, NoVariant, 300, 1800, NoGroup, 30, POINT_XZ(4289, 3349)},
};

static Branch branches06[5] = {
    {59, 71}, {90, 75}, {45, 5}, {15, 5}, {84, 75},
};

static Target targets06[6] = {
    // 0
    {TowardLocation, NoVariant, 67, 0}, {TowardLocation, 9, 55, 0},
    {TowardLocation, NoVariant, 78, 0}, {TowardLocation, NoVariant, 40, 0},
    {TowardLocation, NoVariant, 20, 0}, {TowardLocation, 9, 0, 0},
};

static u8 weights06[96] = {
    /*    0 */  40,   0,   0,  40,  20,  40,  10,   0,  25,  25,  25,  35,   0,  40,   0,  20,
    /*   16 */   5,  40,   0,  35,  10,   0,   0,  90,   0,  10,  25,   5,  35,  25,   0, 100,
    /*   32 */   0,   0,   0,  30,  45,   0,  25,   0,  50,   0,   0,  50,   0,  10,  30,  30,
    /*   48 */   0,  30,  30,  25,   5,  20,  20,  80,   0,   0,  20,  20,  15,  50,  15,  10,
    /*   64 */  25,  30,  35,  85,  15,   0,   0,  40,  25,   0,  35,  70,  30,   0,  90,  10,
    /*   80 */   0,  25,  35,  40,   0,  35,  65,  40,  20,  40,   0,  30,  70, 100,
};

static s16 locations06[10] = {
    122, 165, 152,  47,  53,  49, 121, 141, 155, 162,
};

// Slot 7, resident 7
static Rule rules07[13] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 5, 5, 0, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 22, 5},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 21, 9},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 24, 14},
    {CheckLocations, 0, 0x3F, 0, 2, 5, 15, 18},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 23, 23},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 20, 27},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 18, 31},
    {CheckLocations, 0, 0x01, 0, 1, 4, 19, 35},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 19, 39},
    {LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 15, 4, 0, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 17, 43},
    {LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 0, 1, 0, 48},
};

static Command commands07[49] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {MoveCommand, 3}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 4}, {MoveCommand, 5}, {TargetCommand, 2}, {BranchCommand, 2},
    {MoveCommand, 6}, {MoveCommand, 7}, {MoveCommand, 8}, {BranchCommand, 3},
    // 16
    {MoveCommand, 9}, {MoveCommand, 10}, {MoveCommand, 11}, {TargetCommand, 2},
    {BranchCommand, 2}, {MoveCommand, 12}, {MoveCommand, 13}, {MoveCommand, 14},
    {BranchCommand, 3}, {MoveCommand, 15}, {MoveCommand, 16}, {MoveCommand, 17},
    {BranchCommand, 3}, {MoveCommand, 18}, {MoveCommand, 19}, {MoveCommand, 20},
    // 32
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 21}, {MoveCommand, 22},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 23}, {MoveCommand, 24},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 25}, {MoveCommand, 26},
    {TargetCommand, 2}, {BranchCommand, 2}, {MoveCommand, 27}, {MoveCommand, 28},
    // 48
    {MoveCommand, 29},
};

static Move moves07[30] = {
    // 0
    {TowardLocation, 150, NoVariant, NoVariant, 150, 900, NoGroup, 55, 0},
    {TowardLocation, 180, 9, NoVariant, 180, 450, NoGroup, 45, 0},
    {TowardLocation, 180, 7, NoVariant, 180, 900, NoGroup, 40, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 72, POINT_XZ(29, -81)},
    {TowardPoint, 180, 9, NoVariant, 180, 300, NoGroup, 60, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1500, NoGroup, 15, POINT_XZ(-204, 2111)},
    {TowardPoint, 150, 9, NoVariant, 150, 600, NoGroup, 25, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 7, NoVariant, 240, 1200, NoGroup, 0, POINT_XZ(-204, 2111)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 84, POINT_XZ(2266, 2986)},
    {TowardPoint, 180, 7, NoVariant, 180, 900, NoGroup, 88, POINT_XZ(2266, 2986)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 96, POINT_XZ(2266, 2986)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 1500, NoGroup, 15, 0},
    {TowardLocation, 150, 9, NoVariant, 150, 600, NoGroup, 25, 0},
    {TowardLocation, 240, 7, NoVariant, 240, 1200, NoGroup, 0, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 84, POINT_XZ(2491, 2983)},
    {TowardPoint, 180, 7, NoVariant, 180, 900, NoGroup, 88, POINT_XZ(2491, 2983)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 96, POINT_XZ(2491, 2983)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 84, POINT_XZ(1854, 3457)},
    {TowardPoint, 180, 7, NoVariant, 180, 900, NoGroup, 88, POINT_XZ(1854, 3457)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 96, POINT_XZ(1854, 3457)},
    // 20
    {TowardLocation, 150, NoVariant, NoVariant, 150, 300, NoGroup, 72, 19},
    {TowardLocation, 180, 9, NoVariant, 180, 300, NoGroup, 60, 19},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 300, NoGroup, 72, 0},
    {TowardLocation, 180, 9, NoVariant, 180, 300, NoGroup, 60, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 300, NoGroup, 72, 33},
    {TowardLocation, 180, 9, NoVariant, 180, 300, NoGroup, 60, 33},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1500, NoGroup, 15, POINT_XZ(4318, 2221)},
    {TowardPoint, 150, 9, NoVariant, 150, 600, NoGroup, 25, POINT_XZ(4318, 2221)},
    {TowardPoint, 240, 7, NoVariant, 240, 1200, NoGroup, 0, POINT_XZ(4318, 2221)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 100, 0},
};

static Branch branches07[4] = {
    {50, 35}, {68, 76}, {20, 10}, {80, 92},
};

static Target targets07[3] = {
    {TowardLocation, NoVariant, 30, 0}, {TowardLocation, NoVariant, 64, 0},
    {TowardLocation, NoVariant, 5, 0},
};

static u8 weights07[104] = {
    /*    0 */  80,   0,   0,  20,   0,  65,   0,   0,   0,  35,  45,  30,   0,   0,  25,  30,
    /*   16 */  10,  10,  15,  35,  30,  20,  10,  40,   0,  25,  30,   5,  15,  25,  30,   0,
    /*   32 */   0,  30,  40,  35,   0,   0,  20,  45,  20,   0,   0,  80,   0,  10,  30,   5,
    /*   48 */  20,  35,  20,  40,  10,  30,   0,  30,  30,  10,  15,  15,  15,  30,  20,  35,
    /*   64 */  50,   0,   0,  50,  25,  35,  10,  30,  40,  30,  10,  20,  25,  45,   0,  30,
    /*   80 */   0,  50,   0,  50,   0,   0, 100,   0,   0,   0,  35,  65,   0,   0,   0, 100,
    /*   96 */   0,  30,   0,  70, 100,
};

static s16 locations07[26] = {
    161, 148, 158, 130, 147,  47, 141, 121, 160, 146, 120, 137,  54,  44, 138, 160,
    146, 138,  54,  44, 137, 141,  47, 120, 121,
};

// Slot 8, resident 8
static Rule rules08[14] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 11, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 10, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 9, 8},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 8, 11},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 7, 13},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 6, 16},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 1, 3, 3, 19},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 22},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 25},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 4, 28},
    {CheckLocations, 0, 0x3F, 1, 1, 3, 3, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 32},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 1, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 0, 38},
};

static Command commands08[41] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 2}, {MoveCommand, 3},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 5},
    {BranchCommand, 1}, {MoveCommand, 6}, {TargetCommand, 0}, {BranchCommand, 0},
    // 16
    {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 8},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 9}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 10}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 11}, {MoveCommand, 12}, {MoveCommand, 13}, {BranchCommand, 3},
    // 32
    {MoveCommand, 14}, {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 15},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 16}, {TargetCommand, 0},
    {BranchCommand, 0},
};

static Move moves08[17] = {
    // 0
    {TowardPoint, 90, NoVariant, NoVariant, 60, 120, 0, 49, POINT_XZ(0, -40)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 450, 1, 20, POINT_XZ(71, -45)},
    {TowardPoint, 90, 8, NoVariant, 90, 210, NoGroup, 10, POINT_XZ(71, -45)},
    {TowardPoint, 15, NoVariant, NoVariant, 15, 30, NoGroup, 5, POINT_XZ(71, -45)},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 450, 2, 46, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 450, 0, 52, POINT_XZ(2491, 2983)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 450, 0, 43, POINT_XZ(1854, 3457)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 1, 31, 19},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 1, 31, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 450, 0, 25, POINT_XZ(2244, 1684)},
    {TowardLocation, 120, NoVariant, NoVariant, 300, 450, 0, 25, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 0, 0},
    {TowardPoint, 150, 0, NoVariant, 150, 900, NoGroup, 37, POINT_XZ(16, -4)},
    {TowardPoint, 150, 1, NoVariant, 150, 300, NoGroup, 34, POINT_XZ(16, -4)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 1, 31, 12},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 450, 0, 25, POINT_XZ(4318, 2221)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 450, 0, 25, POINT_XZ(4636, 3180)},
};

static Branch branches08[4] = {
    {15, 0}, {52, 0}, {28, 0}, {40, 0},
};

static Target targets08[1] = {
    {TowardLocation, NoVariant, 0, 0},
};

static ActionGroup groups08[3] = {
    {1, 0, 43}, {1, 0, 54}, {1, 0, 55},
};

static u8 actions08[4] = {
      7,
};

static u8 weights08[56] = {
    /*    0 */ 100,   0,   0,   0,   0,  10,  30,  40,  20,   0,   0,   0,   0,  60,  40,  40,
    /*   16 */  40,  20,   0,   0,  10,  20,  20,  50,   0,  20,  50,  30,  20,  40,  40,  30,
    /*   32 */  40,  30,  25,  40,  35,  30,  70,   0,  10,  80,  10,  50,  20,  30,  30,  50,
    /*   48 */  20,  20,  45,  35,  60,  40,  65,  75,
};

static s16 locations08[12] = {
    163, 138,  66, 123, 165, 152,  54, 137, 120, 149,  45,  67,
};

// Slot 9, resident 9
static Rule rules09[43] = {
    // 0
    {CheckLocations, 0, 0x3C, 1, 1, 5, 14, 0},
    {CheckLocations, 0, 0x03, 0, 1, 6, 17, 5},
    {CheckLocations, 0, 0x3C, 1, 1, 6, 17, 11},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 16, 17},
    {CheckLocations, 0, 0x03, 0, 1, 6, 15, 22},
    {CheckLocations, 0, 0x3C, 1, 1, 6, 15, 28},
    {CheckLocations, 0, 0x03, 0, 1, 5, 13, 34},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 13, 39},
    {CheckLocations, 0, 0x03, 0, 1, 5, 12, 44},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 12, 49},
    {CheckLocations, 0, 0x02, 0, 1, 5, 18, 54},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 18, 59},
    {CheckLocations, 0, 0x02, 0, 1, 5, 22, 64},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 22, 69},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 21, 74},
    {CheckLocations, 0, 0x03, 0, 1, 5, 20, 79},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 20, 84},
    {CheckLocations | LocationFlag0, 0, 0x03, 0, 1, 5, 5, 89},
    {CheckLocations | LocationFlag0, 0, 0x3C, 1, 1, 5, 5, 94},
    {LocationFlag1, 0, 0x03, 0, 0, 5, 0, 99},
    // 20
    {LocationFlag1, 0, 0x3C, 1, 0, 5, 0, 104},
    {CheckLocations, 0, 0x3C, 1, 1, 1, 19, 109},
    {CheckLocations, 0, 0x03, 0, 1, 2, 5, 110},
    {CheckLocations, 0, 0x3C, 2, 1, 2, 5, 112},
    {CheckLocations, 0, 0x03, 0, 1, 5, 2, 114},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 2, 119},
    {CheckLocations, 0, 0x03, 0, 1, 5, 6, 124},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 6, 129},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 7, 134},
    {CheckLocations, 0, 0x03, 0, 1, 6, 4, 139},
    {CheckLocations, 0, 0x3C, 1, 1, 6, 4, 145},
    {CheckLocations, 0, 0x02, 0, 1, 5, 3, 151},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 3, 156},
    {CheckLocations, 0, 0x02, 0, 1, 5, 8, 161},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 8, 166},
    {CheckLocations, 0, 0x02, 0, 1, 5, 10, 171},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 10, 176},
    {CheckLocations, 0, 0x02, 0, 1, 5, 11, 181},
    {CheckLocations, 0, 0x3C, 1, 1, 5, 11, 186},
    {CheckLocations, 0, 0x03, 0, 1, 6, 0, 191},
    // 40
    {CheckLocations, 0, 0x3C, 1, 2, 6, 0, 197},
    {CheckLocations, 0, 0x03, 0, 1, 6, 9, 203},
    {CheckLocations, 0, 0x3C, 1, 1, 6, 9, 209},
};

static Command commands09[215] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {MoveCommand, 3}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 4}, {MoveCommand, 5}, {MoveCommand, 6}, {MoveCommand, 7},
    {TargetCommand, 2}, {BranchCommand, 2}, {MoveCommand, 8}, {MoveCommand, 9},
    // 16
    {MoveCommand, 10}, {MoveCommand, 11}, {TargetCommand, 3}, {BranchCommand, 3},
    {MoveCommand, 12}, {MoveCommand, 13}, {MoveCommand, 14}, {TargetCommand, 4},
    {BranchCommand, 4}, {MoveCommand, 15}, {MoveCommand, 16}, {MoveCommand, 6},
    {MoveCommand, 17}, {TargetCommand, 5}, {BranchCommand, 5}, {MoveCommand, 18},
    // 32
    {MoveCommand, 19}, {MoveCommand, 20}, {MoveCommand, 21}, {BranchCommand, 6},
    {MoveCommand, 22}, {MoveCommand, 23}, {MoveCommand, 24}, {MoveCommand, 21},
    {BranchCommand, 7}, {MoveCommand, 25}, {MoveCommand, 26}, {MoveCommand, 27},
    {MoveCommand, 28}, {BranchCommand, 6}, {MoveCommand, 22}, {MoveCommand, 29},
    // 48
    {MoveCommand, 24}, {MoveCommand, 28}, {BranchCommand, 7}, {MoveCommand, 25},
    {MoveCommand, 30}, {MoveCommand, 27}, {MoveCommand, 31}, {TargetCommand, 6},
    {BranchCommand, 8}, {MoveCommand, 32}, {MoveCommand, 33}, {MoveCommand, 34},
    {TargetCommand, 3}, {BranchCommand, 3}, {MoveCommand, 35}, {MoveCommand, 36},
    // 64
    {MoveCommand, 37}, {TargetCommand, 7}, {BranchCommand, 9}, {MoveCommand, 38},
    {MoveCommand, 39}, {MoveCommand, 37}, {TargetCommand, 8}, {BranchCommand, 10},
    {MoveCommand, 40}, {MoveCommand, 41}, {MoveCommand, 42}, {TargetCommand, 3},
    {BranchCommand, 3}, {MoveCommand, 43}, {MoveCommand, 44}, {MoveCommand, 45},
    // 80
    {TargetCommand, 9}, {BranchCommand, 11}, {MoveCommand, 46}, {MoveCommand, 47},
    {MoveCommand, 48}, {TargetCommand, 3}, {BranchCommand, 12}, {MoveCommand, 49},
    {MoveCommand, 50}, {MoveCommand, 51}, {TargetCommand, 6}, {BranchCommand, 8},
    {MoveCommand, 52}, {MoveCommand, 33}, {MoveCommand, 53}, {TargetCommand, 3},
    // 96
    {BranchCommand, 3}, {MoveCommand, 12}, {MoveCommand, 36}, {MoveCommand, 54},
    {TargetCommand, 10}, {BranchCommand, 13}, {MoveCommand, 52}, {MoveCommand, 55},
    {MoveCommand, 54}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 56},
    {MoveCommand, 57}, {MoveCommand, 58}, {MoveCommand, 59}, {MoveCommand, 60},
    // 112
    {MoveCommand, 61}, {MoveCommand, 62}, {MoveCommand, 63}, {TargetCommand, 6},
    {BranchCommand, 8}, {MoveCommand, 64}, {MoveCommand, 33}, {MoveCommand, 65},
    {TargetCommand, 3}, {BranchCommand, 3}, {MoveCommand, 66}, {MoveCommand, 36},
    {MoveCommand, 67}, {TargetCommand, 6}, {BranchCommand, 8}, {MoveCommand, 68},
    // 128
    {MoveCommand, 47}, {MoveCommand, 69}, {TargetCommand, 0}, {BranchCommand, 14},
    {MoveCommand, 70}, {MoveCommand, 71}, {MoveCommand, 72}, {TargetCommand, 3},
    {BranchCommand, 3}, {MoveCommand, 73}, {MoveCommand, 36}, {MoveCommand, 74},
    {TargetCommand, 11}, {BranchCommand, 15}, {MoveCommand, 75}, {MoveCommand, 76},
    // 144
    {MoveCommand, 39}, {MoveCommand, 74}, {TargetCommand, 12}, {BranchCommand, 16},
    {MoveCommand, 77}, {MoveCommand, 78}, {MoveCommand, 41}, {MoveCommand, 79},
    {TargetCommand, 7}, {BranchCommand, 9}, {MoveCommand, 80}, {MoveCommand, 39},
    {MoveCommand, 79}, {TargetCommand, 8}, {BranchCommand, 10}, {MoveCommand, 81},
    // 160
    {MoveCommand, 41}, {MoveCommand, 82}, {TargetCommand, 7}, {BranchCommand, 9},
    {MoveCommand, 83}, {MoveCommand, 39}, {MoveCommand, 82}, {TargetCommand, 8},
    {BranchCommand, 10}, {MoveCommand, 84}, {MoveCommand, 41}, {MoveCommand, 85},
    {TargetCommand, 7}, {BranchCommand, 9}, {MoveCommand, 86}, {MoveCommand, 39},
    // 176
    {MoveCommand, 85}, {TargetCommand, 8}, {BranchCommand, 10}, {MoveCommand, 87},
    {MoveCommand, 41}, {MoveCommand, 88}, {TargetCommand, 7}, {BranchCommand, 9},
    {MoveCommand, 89}, {MoveCommand, 39}, {MoveCommand, 88}, {TargetCommand, 8},
    {BranchCommand, 10}, {MoveCommand, 90}, {MoveCommand, 41}, {MoveCommand, 91},
    // 192
    {TargetCommand, 13}, {BranchCommand, 17}, {MoveCommand, 92}, {MoveCommand, 93},
    {MoveCommand, 94}, {MoveCommand, 95}, {TargetCommand, 5}, {BranchCommand, 18},
    {MoveCommand, 96}, {MoveCommand, 97}, {MoveCommand, 98}, {MoveCommand, 99},
    {TargetCommand, 13}, {BranchCommand, 19}, {MoveCommand, 100}, {MoveCommand, 16},
    // 208
    {MoveCommand, 6}, {MoveCommand, 101}, {TargetCommand, 14}, {BranchCommand, 20},
    {MoveCommand, 102}, {MoveCommand, 103}, {MoveCommand, 104},
};

static Move moves09[105] = {
    // 0
    {TowardPoint, 210, NoVariant, NoVariant, 210, 600, NoGroup, 434, POINT_XZ(-204, 2111)},
    {TowardPoint, 36, 8, NoVariant, 36, 45, NoGroup, 319, POINT_XZ(-204, 2111)},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 334, POINT_XZ(-204, 2111)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 234, 0},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 168, 0},
    {TowardLocation, 120, 8, NoVariant, 120, 150, NoGroup, 96, 0},
    {TowardLocation, 150, 12, NoVariant, 150, 900, NoGroup, 18, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 192, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 168, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 174, 0},
    {TowardLocation, 150, 9, NoVariant, 150, 900, NoGroup, 18, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, POINT_XZ(0, -40)},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 12, 0},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 294, POINT_XZ(0, -40)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 186, 0},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 210, 0},
    {TowardLocation, 120, 8, NoVariant, 120, 150, NoGroup, 12, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 198, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 264, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 270, 0},
    // 20
    {TowardLocation, 150, 9, NoVariant, 150, 900, NoGroup, 288, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 399, POINT_XZ(2266, 2986)},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 414, 0},
    {TowardPoint, 120, 8, NoVariant, 120, 150, NoGroup, 424, POINT_XZ(2266, 2986)},
    {TowardLocation, 150, 12, NoVariant, 150, 900, NoGroup, 409, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 414, 0},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(2266, 2986)},
    {TowardLocation, 150, 9, NoVariant, 150, 900, NoGroup, 409, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 399, POINT_XZ(2491, 2983)},
    {TowardPoint, 120, 8, NoVariant, 120, 150, NoGroup, 424, POINT_XZ(2491, 2983)},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(2491, 2983)},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 324, 22},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 319, 22},
    {TowardLocation, 120, 8, NoVariant, 120, 150, NoGroup, 174, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, 22},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 12, 22},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 294, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 309, POINT_XZ(1854, 3457)},
    {TowardPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(1854, 3457)},
    {TowardLocation, 150, 12, NoVariant, 150, 900, NoGroup, 90, 0},
    // 40
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 174, POINT_XZ(1854, 3457)},
    {TowardLocation, 150, 9, NoVariant, 150, 900, NoGroup, 90, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, 19},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 12, 19},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 294, 19},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 240, NoGroup, 469, 0},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 459, 0},
    {TowardLocation, 120, 8, NoVariant, 120, 150, NoGroup, 374, 0},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 600, NoGroup, 469, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 459, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 474, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 324, 0},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 319, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 600, NoGroup, 434, 0},
    {TowardLocation, 120, 8, NoVariant, 120, 150, NoGroup, 444, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 319, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 334, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 409, 0},
    {TowardPoint, 120, 10, NoVariant, 900, 2100, 0, 479, POINT_XZ(64, -27)},
    // 60
    {TowardPoint, 150, 16, NoVariant, 150, 300, NoGroup, 479, POINT_XZ(64, -27)},
    {TowardPoint, 90, 2, NoVariant, 900, 2100, 1, 479, POINT_XZ(64, -27)},
    {TowardPoint, 150, 0, NoVariant, 150, 300, NoGroup, 479, POINT_XZ(64, -27)},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 600, NoGroup, 324, 10},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 319, 10},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, 10},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 12, 10},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 379, 0},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 359, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 900, NoGroup, 369, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 174, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 359, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 12, 12},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 12, 12},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 114, POINT_XZ(4318, 2221)},
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 102, 0},
    {TowardPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(4318, 2221)},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 102, 0},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 240, POINT_XZ(4318, 2221)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 309, POINT_XZ(2156, 2283)},
    // 80
    {AwayFromPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 120, 7, NoVariant, 120, 150, NoGroup, 174, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 309, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 120, 7, NoVariant, 120, 150, NoGroup, 174, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 309, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 120, 7, NoVariant, 120, 150, NoGroup, 174, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 309, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 120, 7, NoVariant, 120, 150, NoGroup, 174, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 258, POINT_XZ(4636, 3180)},
    {TowardPoint, 36, 9, NoVariant, 36, 45, NoGroup, 6, POINT_XZ(4636, 3180)},
    {TowardPoint, 120, 8, NoVariant, 120, 150, NoGroup, 96, POINT_XZ(4636, 3180)},
    {TowardPoint, 150, 12, NoVariant, 150, 900, NoGroup, 18, POINT_XZ(4636, 3180)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 84, POINT_XZ(4636, 3180)},
    {TowardPoint, 36, 8, NoVariant, 36, 45, NoGroup, 6, POINT_XZ(4636, 3180)},
    {TowardPoint, 120, 7, NoVariant, 120, 150, NoGroup, 60, POINT_XZ(4636, 3180)},
    {TowardPoint, 150, 9, NoVariant, 150, 900, NoGroup, 54, POINT_XZ(4636, 3180)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 450, NoGroup, 72, 0},
    // 100
    {TowardLocation, 36, 9, NoVariant, 36, 45, NoGroup, 6, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 450, NoGroup, 36, 0},
    {TowardLocation, 36, 8, NoVariant, 36, 45, NoGroup, 78, 0},
    {TowardLocation, 120, 7, NoVariant, 120, 150, NoGroup, 144, 0},
    {TowardLocation, 150, 9, NoVariant, 150, 900, NoGroup, 138, 0},
};

static Branch branches09[21] = {
    // 0
    {429, 329}, {228, 216}, {162, 180}, {349, 120}, {156, 204}, {222, 276},
    {404, 384}, {419, 389}, {314, 344}, {304, 384}, {394, 389}, {464, 454},
    {464, 150}, {449, 354}, {364, 354}, {108, 150}, {126, 252}, {282, 24},
    {66, 48}, {42, 30}, {0, 132},
};

static Target targets09[15] = {
    // 0
    {TowardLocation, NoVariant, 329, 0}, {TowardLocation, NoVariant, 246, 0},
    {TowardLocation, NoVariant, 180, 0}, {TowardLocation, NoVariant, 150, 0},
    {TowardLocation, NoVariant, 204, 0}, {TowardLocation, NoVariant, 48, 0},
    {TowardLocation, NoVariant, 339, 0}, {TowardLocation, NoVariant, 299, 0},
    // 8
    {TowardLocation, NoVariant, 389, 0}, {TowardLocation, NoVariant, 454, 0},
    {TowardLocation, NoVariant, 439, 0}, {TowardLocation, NoVariant, 120, 0},
    {TowardLocation, NoVariant, 252, 0}, {TowardLocation, NoVariant, 24, 0},
    {TowardLocation, NoVariant, 132, 0},
};

static ActionGroup groups09[2] = {
    {1, 0, 329}, {1, 1, 339},
};

static u8 actions09[4] = {
     11,   1,
};

static u8 weights09[484] = {
    /*    0 */   0,  15,  20,  30,  15,  20,  10,  20,  30,   0,   0,  40,  40,  30,  30,   0,
    /*   16 */   0,   0,  30,  70,   0,   0,   0,   0,  20,   0,   0,   0,  30,  50,  40,   0,
    /*   32 */   0,   0,  10,  50,  20,  20,   5,   0,  15,  40,   0,  10,  20,  25,  30,  15,
    /*   48 */  20,   0,   0,   0,  40,  40,  30,  30,   0,   0,   0,  40,  30,  20,  40,  10,
    /*   64 */   0,   0,   0,  10,  25,  35,  10,  20,  20,  20,  10,   0,  20,  30,  20,   0,
    /*   80 */  40,   0,   0,  40,  45,   0,   5,   0,  20,  30,  40,  60,   0,   0,   0,   0,
    /*   96 */  40,  40,  20,   0,   0,   0,  30,  20,  30,   0,   0,  20,   0,  25,  10,  30,
    /*  112 */  25,  10,  70,  10,   5,   0,  15,   0,  60,   0,   0,   0,  40,   0,   0,  25,
    /*  128 */  15,  45,  10,   5,  20,   0,   0,   0,  20,  60,  30,  20,  20,  20,   0,  10,
    /*  144 */  10,  40,  50,   0,   0,   0,  70,   0,   0,   0,  30,   0,  10,  10,  20,  25,
    /*  160 */  35,   0,  10,  15,  20,  30,  15,  10,  10,  20,  40,   0,   0,  30,  40,  20,
    /*  176 */  40,   0,   0,   0,  20,   0,   0,   0,  45,  35,  20,  15,  20,   0,   0,  45,
    /*  192 */  30,  20,  20,   0,   0,  30,  10,  15,  10,   0,   0,  65,  40,   0,   0,   0,
    /*  208 */  15,  45,  10,  20,  20,   0,   0,  50,  25,   0,   0,   0,  25,  50,  10,   5,
    /*  224 */  25,  25,  15,  20,  15,  15,  25,  15,  30,   0,  20,  30,  20,   0,   0,  30,
    /*  240 */  20,  20,  40,  20,   0,   0,  50,   0,   0,   0,  15,  35,  40,   0,   0,   0,
    /*  256 */  60,   0,  35,   5,   5,   0,  10,  45,  10,  10,  40,   0,   0,  40,  20,  30,
    /*  272 */  50,   0,   0,   0,  40,   0,   0,   0,  20,  40,   0,  15,  25,  25,  15,  20,
    /*  288 */  30,  30,   0,  10,   0,  30,  30,  20,  10,  40,   0,  60,   0,   0,  40,   0,
    /*  304 */  30,  25,  10,  25,  10,  70,  10,   5,  15,   0,  10,  10,  25,  20,  35,  30,
    /*  320 */  20,  50,   0,   0,  30,  40,  30,   0,   0,  75,   0,   0,   0,  25,  30,  10,
    /*  336 */  40,  20,   0,  65,   0,   0,   0,  35,  35,   0,   0,   0,  65,  10,  15,  25,
    /*  352 */  30,  20,  50,   0,   0,   0,  50,  30,  30,  40,   0,   0,  10,  15,  15,  45,
    /*  368 */  15,  50,  20,  30,   0,   0,  60,   0,  40,   0,   0,  30,  50,  20,   0,   0,
    /*  384 */  70,   0,   0,  30,   0,  40,   0,   0,  60,   0,  45,  25,  15,  10,   5,  70,
    /*  400 */  15,   0,  15,   0,  25,  10,  30,  25,  10, 100,   0,   0,   0,   0,  50,  30,
    /*  416 */   0,   0,  20,  25,  15,  45,  10,   5,  80,  20,   0,   0,   0,   0,  15,  25,
    /*  432 */  45,  15,  70,  15,  15,   0,   0,  85,   0,   0,   0,  15,  50,  10,  40,   0,
    /*  448 */   0,   0,  15,  25,  30,  30,  80,   0,   0,   0,  20,  20,  20,  60,   0,   0,
    /*  464 */   0,  15,  25,  50,  10,  10,  30,  60,   0,   0,  40,   0,  40,  20,   0,  75,
    /*  480 */  25,
};

static s16 locations09[24] = {
    163, 164,  65, 142, 138, 116,  68,  66, 143, 147, 144, 145, 120, 121, 141, 149,
     67, 148,  51, 165,  46,  54, 137,
};

// Slot 10, resident 10
static Rule rules10[6] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 0, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 1, 4},
    {LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 10},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 13},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 16},
};

static Command commands10[19] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 3},
    {TargetCommand, 1}, {BranchCommand, 2}, {MoveCommand, 4}, {TargetCommand, 1},
    {BranchCommand, 3}, {MoveCommand, 5}, {TargetCommand, 1}, {BranchCommand, 4},
    // 16
    {MoveCommand, 6}, {TargetCommand, 1}, {BranchCommand, 5},
};

static Move moves10[7] = {
    // 0
    {TowardLocation, 255, 9, NoVariant, 300, 450, NoGroup, 8, 0},
    {TowardLocation, 20, NoVariant, NoVariant, 20, 30, NoGroup, 4, 0},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 300, NoGroup, 28, POINT_XZ(0, -40)},
    {TowardLocation, 255, NoVariant, NoVariant, 450, 600, NoGroup, 16, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 210, NoGroup, 8, 10},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 180, NoGroup, 19, 11},
    {TowardLocation, 255, NoVariant, NoVariant, 450, 900, NoGroup, 16, 0},
};

static Branch branches10[6] = {
    {12, 0}, {16, 0}, {31, 0}, {22, 0}, {25, 0}, {19, 0},
};

static Target targets10[2] = {
    {TowardLocation, 7, 0, 0}, {TowardLocation, NoVariant, 0, 0},
};

static u8 weights10[36] = {
    /*    0 */ 100,   0,   0,   0,  60,  40,   0,   0,  30,  50,  20,   0,   0,   0,  20,  80,
    /*   16 */  60,  20,  20,  50,  30,  20,  30,  20,  50,  50,  20,  30,  70,  20,  10,  30,
    /*   32 */  30,  40,
};

static s16 locations10[6] = {
    148,  67,  65,  68,  66,
};

// Slot 11, resident 11
static Rule rules11[7] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 0, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 1, 3},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 2, 6},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 9},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 3, 15},
    {CheckLocations, 0, 0x3F, 0, 1, 8, 4, 16},
};

static Command commands11[24] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 2}, {TargetCommand, 0},
    {BranchCommand, 2}, {MoveCommand, 3}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 5},
    // 16
    {MoveCommand, 6}, {MoveCommand, 7}, {MoveCommand, 8}, {MoveCommand, 9},
    {TargetCommand, 1}, {BranchCommand, 4}, {TargetCommand, 2}, {MoveCommand, 10},
};

static Move moves11[11] = {
    // 0
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 71, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 56, POINT_XZ(2266, 2986)},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 900, NoGroup, 74, 33},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 900, NoGroup, 83, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 900, NoGroup, 56, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 59, 0},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 0, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 100, 9, NoVariant, 100, 150, NoGroup, 8, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 16, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 95, 8, NoVariant, 95, 150, NoGroup, 8, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 150, 210, NoGroup, 48, POINT_XZ(2294, 1243)},
};

static Branch branches11[5] = {
    {68, 59}, {62, 59}, {77, 80}, {65, 59}, {24, 40},
};

static Target targets11[3] = {
    {TowardLocation, NoVariant, 59, 0}, {TowardLocation, 7, 40, 0},
    {TowardLocation, NoVariant, 32, 0},
};

static u8 weights11[88] = {
    /*    0 */   0, 100,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,
    /*   16 */   0,   0,   0,  20,  80,   0,   0,   0,   0,   0,   0,   0,   0,  40,  30,  30,
    /*   32 */   0,   0,   0,   0,   0,  20,  20,  60,   0,   0,   0,   0,   0,   0,   0, 100,
    /*   48 */   0,   0,   0,   0,   0,  30,  50,  20,  40,  40,  20, 100,   0,   0,  35,  40,
    /*   64 */  25,  55,  20,  25,  80,  15,   5,  85,  10,   5,  25,  60,  15,  25,  15,  60,
    /*   80 */  50,  50,   0,  60,  20,  20,
};

static s16 locations11[6] = {
    141, 121,  44, 165, 166,
};

// Slot 12, resident 12
static Rule rules12[21] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 13, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 14, 5},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 15, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 16, 9},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 17, 12},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 18, 14},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 17},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 19, 23},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 11, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 30},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 33},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 36},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 39},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 42},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 9, 45},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 10, 48},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 2, 51},
    // 20
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 54},
};

static Command commands12[57] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 2}, {BranchCommand, 1}, {MoveCommand, 3},
    {BranchCommand, 1}, {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 5}, {BranchCommand, 1}, {MoveCommand, 6}, {TargetCommand, 0},
    // 16
    {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 9},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 10}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 11}, {MoveCommand, 12}, {TargetCommand, 0},
    // 32
    {BranchCommand, 4}, {MoveCommand, 13}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 14}, {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 15},
    {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 16}, {TargetCommand, 0},
    {BranchCommand, 4}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 4},
    // 48
    {MoveCommand, 18}, {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 19},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 20}, {TargetCommand, 0},
    {BranchCommand, 5},
};

static Move moves12[21] = {
    // 0
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 18, POINT_XZ(1298, 931)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1800, NoGroup, 33, POINT_XZ(2195, 2955)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1800, NoGroup, 33, POINT_XZ(2266, 2986)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1800, NoGroup, 33, POINT_XZ(2491, 2983)},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 120, NoGroup, 9, 22},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1800, NoGroup, 33, POINT_XZ(1854, 3457)},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 120, NoGroup, 9, 19},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 120, NoGroup, 9, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 1800, NoGroup, 27, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 18, POINT_XZ(2244, 1684)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 900, NoGroup, 18, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 6, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, 0},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 120, NoGroup, 9, 21},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, POINT_XZ(4318, 2221)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, POINT_XZ(2156, 2283)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, POINT_XZ(1930, 2170)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, POINT_XZ(1865, 2000)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 0, POINT_XZ(1815, 2101)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 18, POINT_XZ(4636, 3180)},
    // 20
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 21, 0},
};

static Branch branches12[6] = {
    {15, 6}, {35, 6}, {12, 6}, {30, 6}, {3, 6}, {24, 6},
};

static Target targets12[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static u8 weights12[40] = {
    /*    0 */  80,  20,   0,  65,  20,  15, 100,   0,   0,  20,  50,  30,  50,   0,  50,  30,
    /*   16 */  35,  35,  20,  45,  35,  10,  40,  50,  10,  10,  80,  20,  40,  40,  30,  40,
    /*   32 */  30,  40,  60,  50,  50,
};

static s16 locations12[20] = {
    166, 158, 164, 163, 138, 142,  50, 146, 143, 144, 145, 165, 155,  86, 121, 120,
     51, 137,  54, 152,
};

// Slot 13, resident 13
static Rule rules13[37] = {
    // 0
    {CheckLocations, 0, 0x03, 0, 1, 6, 12, 0},
    {CheckLocations, 0, 0x38, 2, 1, 4, 13, 6},
    {CheckLocations, 0, 0x04, 1, 1, 3, 14, 10},
    {CheckLocations, 0, 0x38, 2, 1, 3, 14, 13},
    {CheckLocations, 0, 0x04, 1, 1, 3, 15, 16},
    {CheckLocations, 0, 0x38, 2, 1, 2, 15, 19},
    {CheckLocations, 0, 0x03, 0, 1, 3, 16, 21},
    {CheckLocations, 0, 0x38, 2, 1, 2, 16, 24},
    {CheckLocations, 0, 0x04, 1, 1, 3, 17, 26},
    {CheckLocations, 0, 0x38, 2, 1, 2, 17, 29},
    {CheckLocations, 0, 0x04, 1, 1, 3, 18, 31},
    {CheckLocations, 0, 0x38, 2, 1, 4, 18, 34},
    {CheckLocations, 0, 0x02, 0, 1, 3, 7, 38},
    {CheckLocations, 0, 0x38, 2, 1, 2, 7, 41},
    {CheckLocations, 0, 0x38, 2, 1, 4, 19, 43},
    {CheckLocations, 0, 0x03, 0, 2, 5, 2, 47},
    {CheckLocations, 0, 0x38, 2, 2, 3, 2, 52},
    {CheckLocations, 0, 0x38, 2, 1, 4, 11, 55},
    {CheckLocations, 0, 0x03, 0, 1, 5, 4, 59},
    {LocationFlag0, 0, 0x03, 0, 0, 3, 0, 64},
    // 20
    {LocationFlag0, 0, 0x04, 1, 0, 3, 0, 67},
    {LocationFlag0, 0, 0x38, 2, 0, 3, 0, 70},
    {CheckLocations, 0, 0x03, 0, 1, 3, 5, 73},
    {CheckLocations, 0, 0x04, 1, 1, 3, 5, 76},
    {LocationFlag1, 0, 0x03, 0, 0, 5, 0, 79},
    {LocationFlag1, 0, 0x04, 1, 0, 3, 0, 84},
    {LocationFlag1, 0, 0x38, 2, 0, 3, 0, 87},
    {CheckLocations, 0, 0x03, 0, 1, 5, 6, 90},
    {CheckLocations, 0, 0x04, 1, 1, 5, 6, 95},
    {CheckLocations, 0, 0x38, 2, 1, 3, 6, 100},
    {CheckLocations, 0, 0x04, 1, 2, 3, 0, 103},
    {CheckLocations, 0, 0x38, 2, 2, 3, 0, 106},
    {CheckLocations, 0, 0x03, 0, 1, 5, 8, 109},
    {CheckLocations, 0, 0x03, 0, 1, 8, 9, 114},
    {CheckLocations, 0, 0x04, 1, 1, 7, 9, 122},
    {CheckLocations, 0, 0x38, 2, 1, 7, 9, 129},
    {CheckLocations, 0, 0x04, 1, 1, 5, 10, 136},
};

static Command commands13[141] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {MoveCommand, 3}, {MoveCommand, 4}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 5}, {MoveCommand, 6}, {TargetCommand, 1},
    {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 1}, {BranchCommand, 3},
    // 16
    {MoveCommand, 8}, {BranchCommand, 4}, {MoveCommand, 9}, {MoveCommand, 10},
    {BranchCommand, 5}, {MoveCommand, 11}, {BranchCommand, 6}, {MoveCommand, 12},
    {MoveCommand, 13}, {BranchCommand, 5}, {MoveCommand, 14}, {BranchCommand, 4},
    {MoveCommand, 15}, {MoveCommand, 16}, {BranchCommand, 5}, {MoveCommand, 17},
    // 32
    {TargetCommand, 1}, {BranchCommand, 7}, {MoveCommand, 18}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 5}, {MoveCommand, 19}, {BranchCommand, 6},
    {MoveCommand, 20}, {MoveCommand, 21}, {BranchCommand, 5}, {MoveCommand, 22},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 5}, {MoveCommand, 23},
    // 48
    {TargetCommand, 1}, {BranchCommand, 8}, {MoveCommand, 1}, {MoveCommand, 24},
    {MoveCommand, 25}, {TargetCommand, 1}, {BranchCommand, 9}, {MoveCommand, 26},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 5}, {MoveCommand, 27},
    {TargetCommand, 1}, {BranchCommand, 10}, {MoveCommand, 1}, {MoveCommand, 24},
    // 64
    {MoveCommand, 28}, {TargetCommand, 1}, {BranchCommand, 11}, {MoveCommand, 29},
    {TargetCommand, 1}, {BranchCommand, 7}, {MoveCommand, 30}, {TargetCommand, 1},
    {BranchCommand, 12}, {MoveCommand, 31}, {TargetCommand, 1}, {BranchCommand, 11},
    {MoveCommand, 32}, {TargetCommand, 1}, {BranchCommand, 7}, {MoveCommand, 33},
    // 80
    {TargetCommand, 1}, {BranchCommand, 0}, {MoveCommand, 1}, {MoveCommand, 2},
    {MoveCommand, 34}, {TargetCommand, 1}, {BranchCommand, 2}, {MoveCommand, 35},
    {TargetCommand, 1}, {BranchCommand, 13}, {MoveCommand, 36}, {TargetCommand, 1},
    {BranchCommand, 14}, {MoveCommand, 37}, {MoveCommand, 38}, {MoveCommand, 39},
    // 96
    {TargetCommand, 1}, {BranchCommand, 15}, {MoveCommand, 40}, {MoveCommand, 41},
    {MoveCommand, 42}, {TargetCommand, 1}, {BranchCommand, 3}, {MoveCommand, 43},
    {TargetCommand, 1}, {BranchCommand, 2}, {MoveCommand, 44}, {TargetCommand, 1},
    {BranchCommand, 3}, {MoveCommand, 45}, {TargetCommand, 1}, {BranchCommand, 0},
    // 112
    {MoveCommand, 46}, {MoveCommand, 2}, {MoveCommand, 47}, {MoveCommand, 48},
    {MoveCommand, 49}, {MoveCommand, 50}, {TargetCommand, 2}, {BranchCommand, 16},
    {TargetCommand, 3}, {MoveCommand, 51}, {MoveCommand, 47}, {MoveCommand, 52},
    {MoveCommand, 53}, {TargetCommand, 4}, {BranchCommand, 17}, {TargetCommand, 5},
    // 128
    {MoveCommand, 54}, {MoveCommand, 47}, {MoveCommand, 55}, {MoveCommand, 56},
    {TargetCommand, 6}, {BranchCommand, 18}, {TargetCommand, 5}, {MoveCommand, 57},
    {MoveCommand, 58}, {TargetCommand, 1}, {BranchCommand, 19}, {MoveCommand, 59},
    {MoveCommand, 60},
};

static Move moves13[61] = {
    // 0
    {TowardLocation, 150, NoVariant, NoVariant, 450, 900, 0, 121, 0},
    {TowardLocation, 210, 9, NoVariant, 210, 300, NoGroup, 133, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 93, 0},
    {TowardLocation, 150, 10, NoVariant, 150, 600, NoGroup, 151, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 40, POINT_XZ(29, -81)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 1, 266, 0},
    {TowardPoint, 180, NoVariant, NoVariant, 150, 1200, 2, 276, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 1200, 3, 273, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1800, 4, 315, POINT_XZ(2241, 2967)},
    {TowardPoint, 120, 9, NoVariant, 120, 240, NoGroup, 318, POINT_XZ(2241, 2967)},
    {TowardPoint, 250, NoVariant, NoVariant, 300, 1200, 5, 324, POINT_XZ(2241, 2967)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 600, 6, 321, POINT_XZ(2266, 2986)},
    {TowardPoint, 210, 9, NoVariant, 210, 300, NoGroup, 306, POINT_XZ(2266, 2986)},
    {TowardPoint, 250, NoVariant, NoVariant, 300, 1200, 5, 324, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1800, 4, 315, POINT_XZ(2491, 2983)},
    {TowardPoint, 120, 9, NoVariant, 120, 240, NoGroup, 318, POINT_XZ(2491, 2983)},
    {TowardPoint, 250, NoVariant, NoVariant, 300, 1200, 5, 324, POINT_XZ(2491, 2983)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 900, 7, 282, 22},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 40, 22},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 600, 6, 321, POINT_XZ(1854, 3457)},
    // 20
    {TowardPoint, 210, 9, NoVariant, 210, 300, NoGroup, 306, POINT_XZ(1854, 3457)},
    {TowardPoint, 250, NoVariant, NoVariant, 300, 1200, 5, 324, POINT_XZ(1854, 3457)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 40, 19},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 600, 8, 187, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 197, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 240, 450, 9, 187, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 40, 33},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 0, 202, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 6, 300, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 900, 7, 282, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 240, 300, 5, 294, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 450, 6, 300, 11},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 900, 7, 282, 11},
    {TowardLocation, 150, NoVariant, NoVariant, 450, 900, 0, 162, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 150, 1200, 2, 276, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 240, 900, 1, 291, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 600, 6, 257, POINT_XZ(4318, 2221)},
    {TowardLocation, 210, 9, NoVariant, 210, 300, NoGroup, 247, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 242, POINT_XZ(4318, 2221)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1800, 10, 232, POINT_XZ(4318, 2221)},
    // 40
    {TowardPoint, 120, 9, NoVariant, 120, 180, NoGroup, 237, POINT_XZ(4318, 2221)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 222, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 1200, 3, 273, POINT_XZ(4318, 2221)},
    {TowardPoint, 180, NoVariant, NoVariant, 150, 1200, 2, 276, POINT_XZ(4636, 3180)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 1200, 3, 273, POINT_XZ(4636, 3180)},
    {TowardPoint, 150, NoVariant, NoVariant, 450, 900, 0, 162, POINT_XZ(4636, 3180)},
    {TowardPoint, 210, 9, NoVariant, 210, 300, NoGroup, 133, POINT_XZ(4636, 3180)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 32, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 100, 10, NoVariant, 100, 150, NoGroup, 40, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 64, POINT_XZ(2294, 1243)},
    {TowardPoint, 95, 9, NoVariant, 95, 150, NoGroup, 48, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 45, NoVariant, NoVariant, 30, 180, NoGroup, 0, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 100, 10, NoVariant, 100, 200, NoGroup, 40, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 93, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 120, NoVariant, NoVariant, 120, 600, 2, 72, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 100, 10, NoVariant, 100, 150, NoGroup, 40, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 31, NoGroup, 114, POINT_XZ(2294, 1243)},
    {AwayFromPoint, 180, NoVariant, NoVariant, 30, 300, 11, 107, POINT_XZ(2294, 1243)},
    {TowardLocation, 240, NoVariant, NoVariant, 300, 900, 12, 177, 0},
    {TowardLocation, 120, 9, NoVariant, 120, 180, NoGroup, 172, 0},
    // 60
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 167, 0},
};

static Branch branches13[20] = {
    // 0
    {127, 145}, {262, 32}, {270, 157}, {285, 227}, {227, 157}, {326, 157},
    {303, 309}, {279, 157}, {192, 207}, {312, 207}, {212, 157}, {288, 157},
    {297, 32}, {285, 207}, {252, 217}, {227, 217}, {56, 16}, {79, 79},
    {100, 86}, {182, 157},
};

static Target targets13[7] = {
    // 0
    {TowardLocation, NoVariant, 139, 0}, {TowardLocation, NoVariant, 157, 0},
    {TowardLocation, 7, 8, 0}, {TowardLocation, NoVariant, 24, 0},
    {TowardLocation, 7, 79, 0}, {TowardLocation, NoVariant, 79, 0},
    {TowardLocation, 7, 79, 0},
};

static ActionGroup groups13[13] = {
    // 0
    {1, 0, 222}, {1, 1, 222}, {1, 2, 177}, {1, 1, 127}, {1, 2, 318},
    {1, 1, 151}, {1, 0, 318}, {1, 2, 328}, {1, 0, 151}, {1, 1, 318},
    {1, 2, 127}, {1, 1, 177}, {1, 2, 121},
};

static u8 actions13[4] = {
      8,   8,   8,
};

static u8 weights13[332] = {
    /*    0 */   0,   0,   0,  40,   0,  30,  30,   0,   0,   0,   0,   0,   0,   0,   0, 100,
    /*   16 */   0,   0,   0,  30,   0,   0,   0,  70,   0,   0,   0,  20,   0,   0,  20,  60,
    /*   32 */   0, 100,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,
    /*   48 */   0,   0,   0,  70,   0,   0,   0,  30,   0,   0,   0,   0,   0,  25,   0,  75,
    /*   64 */   0,  20,   0,   0,  80,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,   0,
    /*   80 */   0,   0,   0,   0,   0, 100,   0,   0,   0,   0,   0,  30,  70,   0,  25,   0,
    /*   96 */  75,   0,   0,   0,   0,   0,   0,   0,  20,   0,  80,   0,   0,   0,   0,  30,
    /*  112 */  30,  40,   0,  20,   0,  80,   0,   0,   0,  20,  35,  20,  10,   0,  15,  25,
    /*  128 */  20,  30,   0,  25,   0,  20,   0,   0,  40,  40,   0,  70,   0,   0,   0,   0,
    /*  144 */  30,  75,   0,   0,  25,   0,   0,  30,  30,   0,   0,   0,  40, 100,   0,   0,
    /*  160 */   0,   0,  25,  40,  20,  15,   0,   0,  50,   0,  50,   0,  20,  30,   0,  20,
    /*  176 */  30,  50,  35,   0,  15,   0,  25,  75,   0,   0,   0,  25,  40,  35,   0,   0,
    /*  192 */  25,  15,  40,   0,  20,   0,   0,   0, 100,   0,  35,  20,  45,   0,   0,  50,
    /*  208 */  50,   0,   0,   0,  30,  20,  45,   0,   5,  50,   0,   0,  50,   0,  60,   0,
    /*  224 */   0,  40,   0,  75,  25,   0,   0,   0,  45,  35,   0,  20,   0,   0,   0,   0,
    /*  240 */  25,  75,  25,   0,   0,  75,   0,   0,   0,   0,  40,  60,  20,  10,  40,   0,
    /*  256 */  30,  25,  10,  35,  30,   0,   0,  35,  30,  35,   0,  20,  60,  20,  35,  50,
    /*  272 */  15,  60,  15,  25,  70,  30,   0,  50,  35,  15,  80,  15,   5,  65,  15,  20,
    /*  288 */  30,  15,  55,  20,  55,  25,  20,  20,  60,  45,  20,  35,  20,  35,  45,  60,
    /*  304 */  40,   0,  60,   0,  40,  50,   0,  50,  45,  30,  25,  80,  10,  10,  40,   0,
    /*  320 */  60,  35,  35,  30,  40,  60,  65,  35,  15,
};

static s16 locations13[20] = {
    164, 163,  42,  63,  46,  68, 138, 137, 163, 166, 147,  44, 150,  47, 141,  85,
    121, 120,  51,  54,
};

// Slot 14, resident 14
static Rule rules14[7] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 7, 5, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 10},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 3, 13},
    {CheckLocations | LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 1, 3, 2, 15},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 1, 18},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 0, 19},
};

static Command commands14[22] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 2}, {MoveCommand, 3}, {BranchCommand, 2},
    {MoveCommand, 4}, {MoveCommand, 5}, {MoveCommand, 6}, {BranchCommand, 3},
    {MoveCommand, 7}, {MoveCommand, 8}, {BranchCommand, 4}, {MoveCommand, 9},
    // 16
    {TargetCommand, 0}, {BranchCommand, 5}, {MoveCommand, 10}, {MoveCommand, 11},
    {TargetCommand, 0}, {BranchCommand, 5},
};

static Move moves14[12] = {
    // 0
    {TowardPoint, 90, NoVariant, NoVariant, 150, 1350, 0, 84, POINT_XZ(29, -81)},
    {TowardPoint, 255, 14, 12, 450, 900, NoGroup, 42, POINT_XZ(2210, 3273)},
    {TowardPoint, 120, 15, NoVariant, 120, 150, NoGroup, 49, POINT_XZ(2210, 3273)},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 900, 1, 56, POINT_XZ(2210, 3273)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 2, 21, POINT_XZ(2210, 3273)},
    {TowardPoint, 210, 9, 12, 210, 600, NoGroup, 14, POINT_XZ(2210, 3273)},
    {TowardPoint, 45, NoVariant, NoVariant, 60, 75, 3, 81, POINT_XZ(2266, 2986)},
    {TowardPoint, 120, NoVariant, NoVariant, 150, 400, 1, 66, POINT_XZ(2266, 2986)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 900, 1, 92, POINT_XZ(2491, 2983)},
    {TowardLocation, 90, NoVariant, NoVariant, 300, 900, 1, 72, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 63, 0},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 900, 1, 72, POINT_XZ(1287, 1726)},
};

static Branch branches14[6] = {
    {87, 63}, {35, 7}, {28, 0}, {78, 69}, {90, 63}, {75, 63},
};

static Target targets14[1] = {
    {TowardLocation, NoVariant, 63, 0},
};

static ActionGroup groups14[4] = {
    {1, 0, 94}, {1, 0, 95}, {1, 0, 63}, {1, 1, 63},
};

static u8 actions14[4] = {
      8,  16,
};

static u8 weights14[96] = {
    /*    0 */  40,   0,   0,  60,   0,   0,   0,   0,   0,   0,   0,   0,   0, 100,   0,  30,
    /*   16 */  50,   0,   0,   0,  20,   0,   0,   0,  65,  35,   0,   0,   0,   0,   0,  50,
    /*   32 */  50,   0,   0,   0,  20,  40,   0,   0,   0,  40,   0,  30,  15,   0,   0,   0,
    /*   48 */  55,   0,   0,   0,   0,   0, 100,   0,  15,   0,   0,  55,  30,   0,   0, 100,
    /*   64 */   0,   0,  40,  20,  40,   0,   0, 100,  50,  30,  20,  55,  35,  10,   0,  10,
    /*   80 */  90,  40,   0,  60,  60,  20,  20,  70,  15,  15,  55,  45,  60,  40,  80,  75,
};

static s16 locations14[6] = {
    139, 165,  47, 120, 121,  86,
};

// Slot 15, resident 15
static Rule rules15[14] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 2, 6, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 2},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 11, 5},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 10, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 9, 9},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 11},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 14},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 17},
    {LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 23},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 4, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 27},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 30},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 33},
};

static Command commands15[36] = {
    // 0
    {MoveCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1}, {TargetCommand, 0},
    {BranchCommand, 1}, {MoveCommand, 2}, {BranchCommand, 0}, {MoveCommand, 3},
    {BranchCommand, 0}, {MoveCommand, 4}, {BranchCommand, 0}, {MoveCommand, 5},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 6}, {TargetCommand, 0},
    // 16
    {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 9},
    {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 10}, {MoveCommand, 11},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 12}, {TargetCommand, 0},
    // 32
    {BranchCommand, 4}, {MoveCommand, 13}, {TargetCommand, 0}, {BranchCommand, 5},
};

static Move moves15[14] = {
    // 0
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 32, POINT_XZ(2195, 2955)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 900, NoGroup, 24, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 32, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 32, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 210, 1350, NoGroup, 32, POINT_XZ(1854, 3457)},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 18, 19},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 18, 33},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 300, NoGroup, 12, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 900, NoGroup, 3, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 900, NoGroup, 3, POINT_XZ(2244, 1684)},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 6, 0},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 18, 10},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 900, NoGroup, 3, POINT_XZ(4318, 2221)},
    {TowardLocation, 90, NoVariant, NoVariant, 90, 120, NoGroup, 18, 0},
};

static Branch branches15[6] = {
    {30, 6}, {27, 6}, {21, 6}, {9, 6}, {0, 6}, {15, 6},
};

static Target targets15[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static u8 weights15[36] = {
    /*    0 */  20,  35,  45,  25,  45,  30, 100,   0,   0,  15,  40,  45,  10,  45,  45,  10,
    /*   16 */  10,  80,  10,  40,  50,  15,  50,  35,  30,  50,  20,  35,  45,  20,  50,  50,
    /*   32 */  70,  30,
};

static s16 locations15[14] = {
    166, 158, 138,  65, 165, 152,  46,  44,  54, 137, 120, 121, 148,
};

// Slot 16, resident 16
static Rule rules16[38] = {
    // 0
    {CheckLocations, 0, 0x38, 1, 1, 4, 17, 0},
    {CheckLocations, 0, 0x07, 0, 1, 3, 16, 4},
    {CheckLocations, 0, 0x38, 1, 1, 4, 16, 7},
    {CheckLocations, 0, 0x07, 0, 1, 2, 15, 11},
    {CheckLocations, 0, 0x38, 1, 1, 3, 15, 13},
    {CheckLocations, 0, 0x38, 1, 1, 3, 23, 16},
    {CheckLocations, 0, 0x07, 0, 1, 3, 19, 19},
    {CheckLocations, 0, 0x38, 1, 1, 4, 19, 22},
    {CheckLocations, 0, 0x38, 1, 1, 3, 20, 26},
    {CheckLocations, 0, 0x38, 1, 1, 4, 21, 29},
    {CheckLocations, 0, 0x07, 0, 2, 3, 0, 33},
    {CheckLocations, 0, 0x38, 1, 2, 4, 0, 36},
    {CheckLocations, 0, 0x38, 1, 1, 4, 22, 40},
    {LocationFlag0, 0, 0x07, 0, 0, 3, 0, 44},
    {LocationFlag0, 0, 0x38, 1, 0, 4, 0, 47},
    {CheckLocations, 0, 0x07, 0, 1, 3, 14, 51},
    {CheckLocations, 0, 0x38, 1, 1, 4, 14, 54},
    {CheckLocations, 0, 0x07, 0, 1, 3, 18, 58},
    {LocationFlag1, 0, 0x07, 0, 0, 3, 0, 61},
    {LocationFlag1, 0, 0x38, 1, 0, 4, 0, 64},
    // 20
    {CheckLocations, 0, 0x38, 1, 1, 4, 13, 68},
    {CheckLocations, 0, 0x38, 1, 1, 4, 7, 72},
    {CheckLocations, 0, 0x38, 1, 1, 4, 6, 76},
    {CheckLocations, 0, 0x07, 0, 1, 3, 4, 80},
    {CheckLocations, 0, 0x38, 1, 1, 4, 4, 83},
    {CheckLocations, 0, 0x38, 1, 1, 4, 8, 87},
    {CheckLocations, 0, 0x07, 0, 1, 3, 11, 91},
    {CheckLocations, 0, 0x38, 1, 1, 4, 11, 94},
    {CheckLocations, 0, 0x07, 0, 1, 3, 12, 98},
    {CheckLocations, 0, 0x38, 1, 1, 4, 12, 101},
    {CheckLocations, 0, 0x07, 0, 1, 3, 10, 105},
    {CheckLocations, 0, 0x38, 1, 1, 4, 10, 108},
    {CheckLocations, 0, 0x07, 0, 1, 3, 9, 112},
    {CheckLocations, 0, 0x38, 1, 1, 4, 9, 115},
    {CheckLocations, 0, 0x07, 0, 2, 3, 2, 119},
    {CheckLocations, 0, 0x38, 1, 2, 4, 2, 122},
    {CheckLocations, 0, 0x07, 0, 1, 5, 5, 126},
    {CheckLocations, 0, 0x38, 1, 1, 5, 5, 131},
};

static Command commands16[136] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 3},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 4}, {MoveCommand, 5},
    {BranchCommand, 3}, {MoveCommand, 6}, {BranchCommand, 4}, {MoveCommand, 7},
    // 16
    {MoveCommand, 8}, {BranchCommand, 4}, {MoveCommand, 9}, {MoveCommand, 10},
    {TargetCommand, 1}, {BranchCommand, 5}, {MoveCommand, 11}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 1}, {MoveCommand, 12}, {BranchCommand, 4},
    {MoveCommand, 13}, {MoveCommand, 14}, {TargetCommand, 0}, {BranchCommand, 0},
    // 32
    {MoveCommand, 1}, {MoveCommand, 15}, {TargetCommand, 1}, {BranchCommand, 6},
    {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 7}, {MoveCommand, 17},
    {MoveCommand, 18}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 19}, {TargetCommand, 1}, {BranchCommand, 8}, {MoveCommand, 20},
    // 48
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1}, {MoveCommand, 21},
    {TargetCommand, 1}, {BranchCommand, 5}, {MoveCommand, 22}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 1}, {MoveCommand, 23}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 24}, {TargetCommand, 1}, {BranchCommand, 1},
    // 64
    {MoveCommand, 25}, {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 26},
    {MoveCommand, 27}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 28}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 29}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    // 80
    {MoveCommand, 30}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 31},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 32}, {MoveCommand, 33},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 34}, {MoveCommand, 35},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 36}, {TargetCommand, 0},
    // 96
    {BranchCommand, 2}, {MoveCommand, 37}, {MoveCommand, 38}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 39}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 40}, {MoveCommand, 41}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 42}, {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 43},
    // 112
    {MoveCommand, 44}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 45},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 46}, {MoveCommand, 47},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 48}, {TargetCommand, 0},
    {BranchCommand, 2}, {MoveCommand, 49}, {MoveCommand, 50}, {TargetCommand, 1},
    // 128
    {BranchCommand, 9}, {MoveCommand, 51}, {TargetCommand, 2}, {MoveCommand, 52},
    {TargetCommand, 3}, {BranchCommand, 10}, {MoveCommand, 53}, {MoveCommand, 54},
};

static Move moves16[55] = {
    // 0
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 23},
    {TowardLocation, 120, 8, NoVariant, 150, 600, 1, 75, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(-204, 2111)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 150, POINT_XZ(2266, 2986)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, NoGroup, 130, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, NoGroup, 136, POINT_XZ(2266, 2986)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, NoGroup, 130, POINT_XZ(2491, 2983)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, NoGroup, 136, POINT_XZ(2491, 2983)},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 300, NoGroup, 115, 22},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 22},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, NoGroup, 130, POINT_XZ(1854, 3457)},
    {TowardLocation, 240, 8, NoVariant, 300, 1800, NoGroup, 136, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 19},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 600, NoGroup, 103, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 300, 600, 4, 87, 0},
    {TowardLocation, 180, 8, NoVariant, 240, 600, 5, 95, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 33},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 300, NoGroup, 115, 0},
    // 20
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 300, NoGroup, 115, 11},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 11},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(2244, 1684)},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 240, 1200, 2, 59, 0},
    {TowardLocation, 240, 8, NoVariant, 300, 1800, 3, 67, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 10},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 21},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 600, 0, 79, 12},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(4318, 2221)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(4318, 2221)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(4318, 2221)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(1287, 1726)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(1287, 1726)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(1930, 2170)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(1930, 2170)},
    // 40
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(1930, 2170)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(1865, 2000)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(1815, 2101)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(1815, 2101)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(1815, 2101)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 300, NoGroup, 106, POINT_XZ(4636, 3180)},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 1200, 2, 59, POINT_XZ(4636, 3180)},
    {TowardPoint, 240, 8, NoVariant, 300, 1800, 3, 67, POINT_XZ(4636, 3180)},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 240, NoGroup, 50, 0},
    {TowardLocation, 8, NoVariant, NoVariant, 10, 15, 6, 40, 0},
    {TowardLocation, 25, NoVariant, NoVariant, 30, 45, 7, 25, 0},
    {TowardLocation, 240, 8, NoVariant, 300, 1800, 3, 15, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 180, 900, 8, 10, 0},
};

static Branch branches16[11] = {
    {63, 55}, {109, 124}, {63, 83}, {124, 35}, {133, 139}, {118, 127},
    {112, 35}, {91, 99}, {118, 121}, {45, 30}, {20, 0},
};

static Target targets16[4] = {
    // 0
    {TowardLocation, NoVariant, 71, 0}, {TowardLocation, NoVariant, 35, 0},
    {TowardLocation, 7, 35, 160}, {TowardLocation, NoVariant, 5, 0},
};

static ActionGroup groups16[9] = {
    {2, 0, 146}, {1, 2, 142}, {2, 0, 142}, {1, 2, 30}, {2, 0, 148},
    {1, 2, 40}, {1, 3, 35}, {2, 0, 124}, {2, 0, 144},
};

static u8 actions16[4] = {
      7,  11,  11,   8,
};

static u8 weights16[152] = {
    /*    0 */   0,  70,   0,  10,  20,   0,   0,   0,  30,  70,   0,  55,  20,   0,  25,   0,
    /*   16 */  50,   0,  15,  35,   0,  40,  10,  40,  10,   0,   0,  50,  40,  10,  20,  80,
    /*   32 */   0,   0,   0, 100,   0,   0,   0,   0,  50,   0,   0,   0,  50,   0,   0,   0,
    /*   48 */ 100,   0,  10,  30,  60,   0,   0,  50,  40,   0,  10,  10,  25,  25,  40,   0,
    /*   64 */  25,  20,  55,   0,  30,  20,  50,  60,   0,   0,  40,   0,  45,  30,  25,  10,
    /*   80 */  30,  40,  20,  20,  70,   0,  10,  35,  30,  20,  15,  10,  25,  15,  50,  10,
    /*   96 */  35,  30,  25,  50,  25,   0,  25,  50,  20,  30,  25,  35,  40,  25,  40,  35,
    /*  112 */  30,  50,  20,  10,  35,  55,  20,  40,  40,  25,  75,   0,  50,  50,   0,  75,
    /*  128 */  25,   0,  35,  25,  40,   0,  45,  55,  30,  20,  50,  50,   0,  50,  15,  15,
    /*  144 */  35,  20,  10,  10,  15,  20,  60,  40,
};

static s16 locations16[24] = {
     43,  64, 164, 163, 138, 147,  66,  50, 139, 145, 144, 142, 143,  65,  68, 121,
    141,  49, 152,  51, 137,  54,  44, 120,
};

// Slot 17, resident 17
static Rule rules17[22] = {
    // 0
    {CheckLocations, 0, 0x3E, 0, 1, 3, 10, 0},
    {CheckLocations, 0, 0x01, 0, 1, 7, 11, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 7, 12, 10},
    {CheckLocations, 0, 0x01, 0, 1, 3, 13, 17},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 14, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 15, 26},
    {CheckLocations, 0, 0x3E, 0, 1, 6, 16, 32},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 17, 38},
    {LocationFlag0, 0, 0x01, 0, 0, 3, 0, 41},
    {CheckLocations | LocationFlag0, 0, 0x3E, 0, 1, 3, 10, 44},
    {CheckLocations, 0, 0x01, 0, 1, 3, 9, 47},
    {LocationFlag1, 0, 0x01, 0, 0, 3, 0, 50},
    {LocationFlag1, 0, 0x3E, 0, 0, 3, 0, 53},
    {CheckLocations, 0, 0x01, 0, 1, 3, 2, 56},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 2, 59},
    {CheckLocations, 0, 0x3E, 0, 1, 6, 3, 62},
    {CheckLocations, 0, 0x3E, 0, 1, 6, 4, 68},
    {CheckLocations, 0, 0x3E, 0, 1, 6, 5, 74},
    {CheckLocations, 0, 0x3E, 0, 1, 6, 8, 80},
    {CheckLocations, 0, 0x3E, 0, 2, 3, 0, 86},
    // 20
    {CheckLocations, 0, 0x01, 0, 1, 3, 6, 89},
    {CheckLocations, 0, 0x3E, 0, 1, 7, 7, 92},
};

static Command commands17[99] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {BranchCommand, 1}, {MoveCommand, 3}, {MoveCommand, 4},
    {TargetCommand, 1}, {MoveCommand, 5}, {MoveCommand, 6}, {BranchCommand, 2},
    {MoveCommand, 7}, {MoveCommand, 8}, {BranchCommand, 3}, {MoveCommand, 9},
    // 16
    {MoveCommand, 10}, {MoveCommand, 11}, {TargetCommand, 0}, {BranchCommand, 4},
    {MoveCommand, 12}, {MoveCommand, 13}, {BranchCommand, 5}, {MoveCommand, 14},
    {MoveCommand, 4}, {MoveCommand, 15}, {MoveCommand, 16}, {MoveCommand, 17},
    {BranchCommand, 5}, {MoveCommand, 18}, {MoveCommand, 4}, {MoveCommand, 15},
    // 32
    {MoveCommand, 19}, {MoveCommand, 20}, {BranchCommand, 6}, {MoveCommand, 21},
    {MoveCommand, 22}, {MoveCommand, 23}, {MoveCommand, 24}, {TargetCommand, 0},
    {BranchCommand, 7}, {MoveCommand, 25}, {TargetCommand, 0}, {BranchCommand, 8},
    {MoveCommand, 26}, {TargetCommand, 0}, {BranchCommand, 7}, {MoveCommand, 27},
    // 48
    {TargetCommand, 0}, {BranchCommand, 9}, {MoveCommand, 28}, {TargetCommand, 0},
    {BranchCommand, 9}, {MoveCommand, 29}, {TargetCommand, 0}, {BranchCommand, 10},
    {MoveCommand, 30}, {TargetCommand, 0}, {BranchCommand, 9}, {MoveCommand, 31},
    {TargetCommand, 0}, {BranchCommand, 10}, {MoveCommand, 32}, {MoveCommand, 33},
    // 64
    {BranchCommand, 6}, {MoveCommand, 34}, {MoveCommand, 35}, {MoveCommand, 36},
    {MoveCommand, 37}, {MoveCommand, 38}, {BranchCommand, 6}, {MoveCommand, 39},
    {MoveCommand, 40}, {MoveCommand, 41}, {MoveCommand, 42}, {MoveCommand, 43},
    {BranchCommand, 6}, {MoveCommand, 44}, {MoveCommand, 45}, {MoveCommand, 46},
    // 80
    {MoveCommand, 47}, {MoveCommand, 48}, {BranchCommand, 6}, {MoveCommand, 49},
    {MoveCommand, 50}, {MoveCommand, 51}, {MoveCommand, 52}, {TargetCommand, 0},
    {BranchCommand, 10}, {MoveCommand, 53}, {TargetCommand, 0}, {BranchCommand, 11},
    {MoveCommand, 54}, {MoveCommand, 55}, {BranchCommand, 12}, {MoveCommand, 56},
    // 96
    {MoveCommand, 57}, {MoveCommand, 15}, {TargetCommand, 2},
};

static Move moves17[58] = {
    // 0
    {TowardPoint, 180, NoVariant, NoVariant, 450, 900, 0, 214, POINT_XZ(29, -81)},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 133, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 450, 1, 126, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, 25, 32, 450, 900, NoGroup, 63, POINT_XZ(-204, 2111)},
    {TowardLocation, 29, NoVariant, NoVariant, 30, 45, 2, 112, 0},
    {TowardLocation, 120, 26, NoVariant, 120, 150, NoGroup, 105, 0},
    {TowardPoint, 255, 30, 24, 450, 900, NoGroup, 77, POINT_XZ(2241, 2967)},
    {TowardPoint, 120, 31, NoVariant, 120, 150, NoGroup, 0, POINT_XZ(2241, 2967)},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 900, 0, 56, POINT_XZ(2241, 2967)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 2, 42, POINT_XZ(2241, 2967)},
    {TowardPoint, 210, 21, 24, 210, 600, NoGroup, 49, POINT_XZ(2241, 2967)},
    {TowardLocation, 210, NoVariant, NoVariant, 450, 1350, 3, 220, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 133, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 450, 1, 178, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, 25, 32, 450, 900, NoGroup, 0, POINT_XZ(2266, 2986)},
    {TowardLocation, 120, 26, NoVariant, 120, 150, NoGroup, 91, 0},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 133, POINT_XZ(2491, 2983)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 450, 1, 178, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, 25, 32, 450, 900, NoGroup, 0, POINT_XZ(2491, 2983)},
    {TowardPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, POINT_XZ(1854, 3457)},
    // 20
    {TowardPoint, 240, NoVariant, NoVariant, 300, 450, 1, 166, POINT_XZ(1854, 3457)},
    {TowardPoint, 255, 25, 32, 450, 900, NoGroup, 154, POINT_XZ(1854, 3457)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 2, 112, POINT_XZ(1854, 3457)},
    {TowardPoint, 120, 26, NoVariant, 120, 150, NoGroup, 91, POINT_XZ(1854, 3457)},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 900, 0, 211, 33},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 900, 4, 205, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 150, 900, 0, 211, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1350, 3, 199, POINT_XZ(2244, 1684)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 1350, 3, 199, 0},
    {TowardLocation, 90, NoVariant, NoVariant, 300, 1350, 5, 196, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 1350, 3, 199, POINT_XZ(4318, 2221)},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 1350, 5, 196, POINT_XZ(4318, 2221)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 240, NoVariant, NoVariant, 300, 450, 1, 166, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 255, 25, 32, 450, 900, NoGroup, 154, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 29, NoVariant, NoVariant, 30, 45, 2, 112, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 120, 26, NoVariant, 120, 150, NoGroup, 91, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 240, NoVariant, NoVariant, 300, 450, 1, 166, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 255, 25, 32, 450, 900, NoGroup, 154, POINT_XZ(1930, 2170)},
    // 40
    {AwayFromPoint, 29, NoVariant, NoVariant, 30, 45, 2, 112, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 120, 26, NoVariant, 120, 150, NoGroup, 91, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 240, NoVariant, NoVariant, 300, 450, 1, 166, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 255, 25, 32, 450, 900, NoGroup, 154, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 29, NoVariant, NoVariant, 30, 45, 2, 112, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 120, 26, NoVariant, 120, 150, NoGroup, 91, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 240, NoVariant, NoVariant, 300, 450, 1, 166, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 255, 25, 32, 450, 900, NoGroup, 154, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 29, NoVariant, NoVariant, 30, 45, 2, 112, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 120, 26, NoVariant, 120, 150, NoGroup, 91, POINT_XZ(1815, 2101)},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 1350, 5, 196, POINT_XZ(4636, 3180)},
    {TowardPoint, 255, NoVariant, NoVariant, 600, 1350, 5, 190, POINT_XZ(4636, 3180)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 7, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 300, 450, 1, 14, 0},
    {TowardLocation, 255, 25, 32, 450, 900, NoGroup, 0, 0},
    {TowardLocation, 29, NoVariant, NoVariant, 30, 45, 2, 84, 0},
};

static Branch branches17[13] = {
    // 0
    {217, 184}, {119, 98}, {70, 63}, {35, 28}, {223, 184}, {172, 98},
    {21, 160}, {208, 184}, {205, 184}, {202, 184}, {193, 184}, {187, 184},
    {21, 147},
};

static Target targets17[3] = {
    {TowardLocation, NoVariant, 184, 0}, {TowardLocation, NoVariant, 98, 0},
    {TowardLocation, NoVariant, 140, 0},
};

static ActionGroup groups17[6] = {
    {1, 0, 190}, {1, 0, 220}, {1, 0, 184}, {1, 0, 227}, {1, 0, 205},
    {1, 0, 226},
};

static u8 actions17[4] = {
      8,
};

static u8 weights17[228] = {
    /*    0 */   0,   0,   0,   0,   0, 100,   0,   0,  25,  30,  45,   0,   0,   0,   0,  20,
    /*   16 */  25,  45,   0,   0,  10,   0,  35,  10,  45,  10,   0,   0,  40,   0,   0,  60,
    /*   32 */   0,   0,   0,   0,   0,   0,  50,  50,   0,   0,   0,   0,   0,  65,  35,   0,
    /*   48 */   0,   0,  30,  50,   0,   0,   0,  20,  15,   0,   0,  55,  30,   0,   0,   0,
    /*   64 */   0,   0,   0,   0,   0, 100,   0,  20,  40,   0,   0,   0,  40,   0,  30,  15,
    /*   80 */   0,   0,   0,  55,   0,  30,  30,   0,   0,   0,  40,   0,   0,   0,   0, 100,
    /*   96 */   0,   0,   0,  40,   0,  60,   0,   0,   0,   0,   0,   0,   0,  80,  20,   0,
    /*  112 */   0,  50,  50,   0,   0,   0,   0,   0,  35,  10,   0,  10,  45,   0,   0,  20,
    /*  128 */  10,  45,   0,  25,   0,   0,  25,  25,  50,   0,   0,   0,   0,  30,   0,  55,
    /*  144 */   0,   0,  15,   0,  45,   0,  35,  20,   0,   0,   0,   0,   0,  60,   0,  40,
    /*  160 */   0, 100,   0,   0,   0,   0,   0,  20,  25,  55,   0,   0,   0,  50,  25,   0,
    /*  176 */  25,   0,   0,  30,  15,  55,   0,   0, 100,   0,   0,  70,   5,  25,  75,   5,
    /*  192 */  20,  60,  25,  15,  70,  10,  20,  35,  30,  35,  40,  40,  20,  25,  35,  40,
    /*  208 */  55,  35,  10,  50,  30,  20,  50,  20,  30,  60,  20,  20,  30,  45,  25,  45,
    /*  224 */  30,  25,  10,  80,
};

static s16 locations17[18] = {
    164, 163, 138, 142, 143, 144, 163, 147, 145, 152,  47, 141,  85, 149, 121, 120,
    137,  44,
};

// Slot 18, resident 18
static Rule rules18[10] = {
    // 0
    {CheckLocations, 0, 0x01, 0, 1, 3, 6, 0},
    {CheckLocations, 0, 0x01, 0, 1, 3, 5, 3},
    {CheckLocations, 0, 0x01, 0, 1, 3, 7, 6},
    {CheckLocations, 0, 0x01, 0, 1, 3, 4, 9},
    {LocationFlag0, 0, 0x01, 0, 0, 3, 0, 12},
    {CheckLocations, 0, 0x01, 0, 1, 3, 2, 15},
    {LocationFlag1, 0, 0x01, 0, 0, 3, 0, 18},
    {CheckLocations, 0, 0x01, 0, 1, 3, 1, 21},
    {CheckLocations, 0, 0x01, 0, 1, 3, 0, 24},
    {CheckLocations, 0, 0x01, 0, 1, 3, 3, 27},
};

static Command commands18[30] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 2}, {TargetCommand, 0},
    {BranchCommand, 2}, {MoveCommand, 3}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 5},
    // 16
    {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 6}, {TargetCommand, 0},
    {BranchCommand, 4}, {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 4}, {MoveCommand, 9},
    {TargetCommand, 0}, {BranchCommand, 2},
};

static Move moves18[10] = {
    // 0
    {TowardPoint, 200, NoVariant, NoVariant, 450, 1500, 0, 12, POINT_XZ(-204, 2111)},
    {TowardLocation, 150, NoVariant, NoVariant, 300, 900, 0, 24, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 900, 1, 18, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 900, 1, 18, POINT_XZ(2491, 2983)},
    {TowardLocation, 180, NoVariant, NoVariant, 210, 900, 2, 30, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 450, 0, 3, POINT_XZ(2244, 1684)},
    {TowardLocation, 210, NoVariant, NoVariant, 240, 450, 0, 3, 0},
    {TowardLocation, 200, NoVariant, NoVariant, 450, 1500, 0, 12, 0},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 450, 0, 3, POINT_XZ(4318, 2221)},
    {TowardPoint, 240, NoVariant, NoVariant, 300, 900, 1, 18, POINT_XZ(4636, 3180)},
};

static Branch branches18[5] = {
    {9, 6}, {21, 6}, {15, 6}, {27, 6}, {0, 6},
};

static Target targets18[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static ActionGroup groups18[3] = {
    {1, 0, 33}, {1, 0, 27}, {1, 0, 24},
};

static u8 actions18[4] = {
      7,
};

static u8 weights18[36] = {
    /*    0 */  20,  50,  30,  20,  45,  35, 100,   0,   0,  45,  25,  30,  50,  15,  35,  50,
    /*   16 */   0,  50,  65,   0,  35,  35,  40,  25,  40,  45,  15,  30,  20,  50,  35,  45,
    /*   32 */  20,  60,
};

static s16 locations18[8] = {
    138, 146, 152, 163, 120, 149, 141, 121,
};

// Slot 19, resident 19
static Rule rules19[14] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 6, 12, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 11, 6},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 10, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 9, 16},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 1, 6, 8, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 7, 26},
    {LocationFlag1, 0, 0x3F, 0, 0, 6, 0, 32},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 6, 38},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 5, 39},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 4, 45},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 3, 51},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 2, 57},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 1, 63},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 0, 69},
};

static Command commands19[75] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 1}, {MoveCommand, 2}, {MoveCommand, 3}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 4}, {TargetCommand, 1}, {MoveCommand, 5},
    {MoveCommand, 6}, {BranchCommand, 1}, {MoveCommand, 7}, {MoveCommand, 8},
    // 16
    {MoveCommand, 9}, {BranchCommand, 1}, {MoveCommand, 10}, {MoveCommand, 11},
    {MoveCommand, 12}, {TargetCommand, 2}, {BranchCommand, 2}, {MoveCommand, 13},
    {TargetCommand, 3}, {MoveCommand, 14}, {MoveCommand, 15}, {TargetCommand, 4},
    {BranchCommand, 3}, {MoveCommand, 16}, {TargetCommand, 5}, {MoveCommand, 17},
    // 32
    {MoveCommand, 18}, {TargetCommand, 6}, {BranchCommand, 4}, {MoveCommand, 19},
    {TargetCommand, 7}, {MoveCommand, 20}, {MoveCommand, 21}, {MoveCommand, 22},
    {TargetCommand, 2}, {BranchCommand, 2}, {MoveCommand, 23}, {TargetCommand, 3},
    {MoveCommand, 24}, {MoveCommand, 25}, {TargetCommand, 8}, {BranchCommand, 5},
    // 48
    {MoveCommand, 26}, {TargetCommand, 1}, {MoveCommand, 27}, {MoveCommand, 28},
    {TargetCommand, 8}, {BranchCommand, 5}, {MoveCommand, 29}, {TargetCommand, 1},
    {MoveCommand, 30}, {MoveCommand, 31}, {TargetCommand, 6}, {BranchCommand, 4},
    {MoveCommand, 32}, {TargetCommand, 7}, {MoveCommand, 33}, {MoveCommand, 34},
    // 64
    {TargetCommand, 6}, {BranchCommand, 4}, {MoveCommand, 35}, {TargetCommand, 7},
    {MoveCommand, 36}, {MoveCommand, 18}, {TargetCommand, 9}, {BranchCommand, 6},
    {MoveCommand, 37}, {TargetCommand, 10}, {MoveCommand, 38},
};

static Move moves19[39] = {
    // 0
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 174, POINT_XZ(-204, 2111)},
    {TowardPoint, 75, 8, NoVariant, 120, 180, 1, 168, POINT_XZ(-204, 2111)},
    {TowardPoint, 75, NoVariant, NoVariant, 150, 300, 1, 180, POINT_XZ(-204, 2111)},
    {TowardLocation, 29, NoVariant, NoVariant, 30, 45, 0, 174, 0},
    {TowardLocation, 75, 8, NoVariant, 120, 180, 1, 168, 0},
    {TowardLocation, 75, NoVariant, NoVariant, 150, 300, 1, 180, 0},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 198, POINT_XZ(2266, 2986)},
    {TowardPoint, 75, 8, NoVariant, 120, 180, 1, 190, POINT_XZ(2266, 2986)},
    {TowardPoint, 75, NoVariant, NoVariant, 150, 300, 1, 186, POINT_XZ(2266, 2986)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 198, POINT_XZ(2491, 2983)},
    {TowardPoint, 75, 8, NoVariant, 120, 180, 1, 190, POINT_XZ(2491, 2983)},
    {TowardPoint, 75, NoVariant, NoVariant, 150, 300, 1, 186, POINT_XZ(2491, 2983)},
    {TowardLocation, 25, NoVariant, NoVariant, 30, 45, 0, 120, 0},
    {TowardLocation, 240, 8, NoVariant, 450, 600, 1, 108, 0},
    {TowardLocation, 90, NoVariant, NoVariant, 120, 150, 1, 84, 0},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 0, POINT_XZ(3087, 2236)},
    {TowardPoint, 120, 8, NoVariant, 150, 240, 1, 108, POINT_XZ(3087, 2236)},
    {TowardPoint, 150, NoVariant, NoVariant, 300, 450, 1, 132, POINT_XZ(3087, 2236)},
    {TowardLocation, 29, NoVariant, NoVariant, 30, 45, 0, 0, 0},
    {TowardLocation, 75, 8, NoVariant, 120, 180, 1, 24, 0},
    // 20
    {TowardLocation, 75, NoVariant, NoVariant, 150, 300, 1, 30, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 72, 0},
    {TowardPoint, 25, NoVariant, NoVariant, 30, 45, 0, 120, POINT_XZ(-2, -43)},
    {TowardPoint, 240, 8, NoVariant, 450, 600, 1, 108, POINT_XZ(-2, -43)},
    {TowardPoint, 90, NoVariant, NoVariant, 120, 150, 1, 84, POINT_XZ(-2, -43)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 0, POINT_XZ(4318, 2221)},
    {TowardPoint, 90, 8, NoVariant, 120, 180, 1, 42, POINT_XZ(4318, 2221)},
    {TowardPoint, 120, NoVariant, NoVariant, 210, 450, 1, 48, POINT_XZ(4318, 2221)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 0, POINT_XZ(1287, 1726)},
    {TowardPoint, 90, 8, NoVariant, 120, 180, 1, 42, POINT_XZ(1287, 1726)},
    {TowardPoint, 120, NoVariant, NoVariant, 210, 450, 1, 48, POINT_XZ(1287, 1726)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 0, POINT_XZ(4500, 3365)},
    {TowardPoint, 75, 8, NoVariant, 120, 180, 1, 24, POINT_XZ(4500, 3365)},
    {TowardPoint, 75, NoVariant, NoVariant, 150, 300, 1, 30, POINT_XZ(4500, 3365)},
    {TowardPoint, 29, NoVariant, NoVariant, 30, 45, 0, 0, POINT_XZ(4636, 3180)},
    {TowardPoint, 75, 8, NoVariant, 120, 180, 1, 24, POINT_XZ(4636, 3180)},
    {TowardPoint, 75, NoVariant, NoVariant, 150, 300, 1, 30, POINT_XZ(4636, 3180)},
    {TowardLocation, 90, 8, NoVariant, 120, 180, 1, 90, 0},
    {TowardLocation, 115, NoVariant, NoVariant, 150, 300, 1, 96, 0},
};

static Branch branches19[7] = {
    {162, 60}, {194, 202}, {126, 78}, {138, 150}, {18, 12}, {36, 60},
    {66, 114},
};

static Target targets19[11] = {
    // 0
    {TowardLocation, NoVariant, 156, 0}, {TowardLocation, 9, 60, 0},
    {TowardLocation, NoVariant, 72, 0}, {TowardLocation, 9, 78, 0},
    {TowardLocation, NoVariant, 144, 0}, {TowardLocation, 9, 150, 0},
    {TowardLocation, NoVariant, 6, 0}, {TowardLocation, 9, 12, 0},
    // 8
    {TowardLocation, NoVariant, 54, 0}, {TowardLocation, NoVariant, 102, 0},
    {TowardLocation, 9, 114, 0},
};

static ActionGroup groups19[2] = {
    {1, 0, 72}, {1, 0, 206},
};

static u8 actions19[4] = {
      7,
};

static u8 weights19[208] = {
    /*    0 */   0,   0,   0,   0,   0, 100,  15,   0,   0,  75,   0,  10,  35,   0,   0,  60,
    /*   16 */   0,   5,   0,   5,  15,  20,  60,   0,   0,  15,   0,  25,  60,   0,   0,  10,
    /*   32 */   5,  15,  50,  20,   0,  10,  15,  20,  35,  20,   0,  10,   0,  15,  75,   0,
    /*   48 */   0,  20,   5,  40,  15,  20,  40,   0,   0,  20,   0,  40,  25,   0,   0,  60,
    /*   64 */   0,  15,   0,  60,  15,  20,   5,   0, 100,   0,   0,   0,   0,   0,  25,   0,
    /*   80 */   0,  40,  35,   0,   0,   5,   0,  45,  40,  10,   0,  65,   0,  15,  20,   0,
    /*   96 */   0,  60,   5,  15,   0,  20,  35,   0,   0,  30,   0,  35,  25,   0,   0,   0,
    /*  112 */  75,   0,  35,   0,   0,  45,   0,  20,   0,   0,   0,  30,  55,  15,   0,   0,
    /*  128 */  15,  40,  45,   0,   0,  45,   0,  25,  30,   0,   0,  60,  15,  10,  15,   0,
    /*  144 */   0,   0,   0,  50,   0,  50,  20,   0,   0,  40,   0,  40,  35,   0,   0,  55,
    /*  160 */   0,  10,   0,   0,  10,  70,   0,  20,   0,  15,   0,  40,  35,  10,   0,   0,
    /*  176 */   0,  80,   0,  20,   0,  20,   5,  60,   0,  15,   0,   5,  60,  35,   0,   0,
    /*  192 */  55,  45,   0,  10,  70,  20,   0,   0,  80,  20,  25,   0,  60,  15,  90,
};

static s16 locations19[14] = {
    147, 163, 164, 139, 138,  50, 165, 131, 156, 120, 121, 160, 141,
};

// Slot 20, resident 20
static Rule rules20[18] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 15, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 16, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 17, 7},
    {CheckLocations, 0, 0x3F, 2, 1, 3, 19, 10},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 22, 13},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 20, 15},
    {CheckLocations, 0, 0x3F, 1, 1, 3, 21, 17},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 18, 20},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 14, 22},
    {CheckLocations, 0, 0x3F, 2, 5, 3, 0, 26},
    {CheckLocations | LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 6, 3, 0, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 32},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 9, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 10, 38},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 11, 41},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 44},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 13, 47},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 6, 50},
};

static Command commands20[53] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 2}, {MoveCommand, 3},
    {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 4}, {MoveCommand, 5},
    {BranchCommand, 3}, {MoveCommand, 6}, {BranchCommand, 4}, {MoveCommand, 7},
    // 16
    {BranchCommand, 4}, {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 5},
    {MoveCommand, 9}, {BranchCommand, 4}, {MoveCommand, 10}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 2}, {MoveCommand, 11}, {MoveCommand, 12},
    {BranchCommand, 3}, {MoveCommand, 13}, {TargetCommand, 0}, {BranchCommand, 0},
    // 32
    {MoveCommand, 14}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 15},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 16}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 18}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 19},
    // 48
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 20}, {TargetCommand, 0},
    {BranchCommand, 0},
};

static Move moves20[21] = {
    // 0
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(1298, 931)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 0, 23},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 600, NoGroup, 8, 23},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 44, POINT_XZ(29, -81)},
    {TowardPoint, 255, 1, NoVariant, 900, 2700, NoGroup, 35, POINT_XZ(-204, 2111)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 32, POINT_XZ(-204, 2111)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 50, POINT_XZ(2266, 2986)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 50, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 1200, NoGroup, 41, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 50, POINT_XZ(1854, 3457)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 45, NoGroup, 0, 19},
    {TowardPoint, 255, 1, NoVariant, 900, 2700, NoGroup, 35, POINT_XZ(1519, 2260)},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 300, NoGroup, 32, POINT_XZ(1519, 2260)},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(4318, 2221)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(1287, 1726)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(2156, 2283)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(1930, 2170)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(1865, 2000)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(1815, 2101)},
    // 20
    {TowardPoint, 120, NoVariant, NoVariant, 120, 450, NoGroup, 26, POINT_XZ(4636, 3180)},
};

static Branch branches20[6] = {
    {23, 12}, {4, 12}, {47, 12}, {29, 12}, {35, 20}, {38, 12},
};

static Target targets20[2] = {
    {TowardLocation, NoVariant, 20, 0}, {TowardLocation, NoVariant, 16, 0},
};

static u8 weights20[52] = {
    /*    0 */   0,   0, 100,   0,   0,  30,  50,  20,   0,  30,  40,  30,   0, 100,   0,   0,
    /*   16 */   0,   0,   0, 100, 100,   0,   0,  20,  30,  50,  25,  35,  40,  75,   0,  25,
    /*   32 */  65,  20,  15,  50,  50,   0,  30,  15,  55,  25,  55,  20,  60,  20,  20,  70,
    /*   48 */  10,  20,  25,  75,
};

static s16 locations20[24] = {
    126, 142, 143, 144, 145,  47, 164, 163, 138, 139, 142, 143, 144, 145,  54, 155,
     49,  47, 137, 141, 120,  51, 121,
};

// Slot 21, resident 21
static Rule rules21[15] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 7, 13, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 12, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 11, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 10, 16},
    {LocationFlag0, 0, 0x3F, 0, 0, 5, 0, 20},
    {LocationFlag1, 0, 0x3F, 0, 0, 5, 0, 25},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 9, 30},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 8, 36},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 7, 42},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 6, 48},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 5, 54},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 4, 60},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 3, 66},
    {CheckLocations, 0, 0x3F, 0, 2, 5, 0, 72},
    {CheckLocations, 0, 0x3F, 0, 1, 6, 2, 77},
};

static Command commands21[83] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 1}, {MoveCommand, 2}, {MoveCommand, 3}, {MoveCommand, 4},
    {TargetCommand, 2}, {BranchCommand, 1}, {MoveCommand, 5}, {TargetCommand, 3},
    {MoveCommand, 6}, {BranchCommand, 2}, {MoveCommand, 7}, {MoveCommand, 8},
    // 16
    {MoveCommand, 9}, {BranchCommand, 2}, {MoveCommand, 10}, {MoveCommand, 11},
    {MoveCommand, 12}, {TargetCommand, 4}, {BranchCommand, 3}, {MoveCommand, 13},
    {TargetCommand, 3}, {MoveCommand, 14}, {TargetCommand, 2}, {BranchCommand, 4},
    {MoveCommand, 15}, {TargetCommand, 3}, {MoveCommand, 16}, {TargetCommand, 2},
    // 32
    {BranchCommand, 5}, {MoveCommand, 17}, {TargetCommand, 5}, {MoveCommand, 18},
    {MoveCommand, 19}, {TargetCommand, 2}, {BranchCommand, 6}, {MoveCommand, 20},
    {TargetCommand, 6}, {MoveCommand, 21}, {MoveCommand, 22}, {TargetCommand, 2},
    {BranchCommand, 6}, {MoveCommand, 23}, {TargetCommand, 6}, {MoveCommand, 24},
    // 48
    {MoveCommand, 25}, {TargetCommand, 2}, {BranchCommand, 5}, {MoveCommand, 26},
    {TargetCommand, 5}, {MoveCommand, 27}, {MoveCommand, 28}, {TargetCommand, 2},
    {BranchCommand, 5}, {MoveCommand, 29}, {TargetCommand, 5}, {MoveCommand, 30},
    {MoveCommand, 31}, {TargetCommand, 2}, {BranchCommand, 5}, {MoveCommand, 32},
    // 64
    {TargetCommand, 5}, {MoveCommand, 33}, {MoveCommand, 34}, {TargetCommand, 2},
    {BranchCommand, 5}, {MoveCommand, 35}, {TargetCommand, 5}, {MoveCommand, 36},
    {MoveCommand, 37}, {TargetCommand, 2}, {BranchCommand, 1}, {MoveCommand, 38},
    {TargetCommand, 3}, {MoveCommand, 39}, {TargetCommand, 2}, {BranchCommand, 6},
    // 80
    {MoveCommand, 40}, {TargetCommand, 6}, {MoveCommand, 41},
};

static Move moves21[42] = {
    // 0
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 42, POINT_XZ(1298, 931)},
    {TowardPoint, 255, 9, NoVariant, 600, 1200, NoGroup, 35, POINT_XZ(1298, 931)},
    {TowardPoint, 150, 8, NoVariant, 150, 600, NoGroup, 28, POINT_XZ(1298, 931)},
    {TowardPoint, 255, 7, NoVariant, 900, 2700, 0, 21, POINT_XZ(1298, 931)},
    {TowardPoint, 210, NoVariant, NoVariant, 750, 1200, 1, 139, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, 9, NoVariant, 450, 600, NoGroup, 149, POINT_XZ(-204, 2111)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 206, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 202, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 198, POINT_XZ(2266, 2986)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 206, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 202, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 198, POINT_XZ(2491, 2983)},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 150, NoGroup, 144, 0},
    {TowardLocation, 255, 9, NoVariant, 600, 1200, NoGroup, 189, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 150, NoGroup, 174, 0},
    {TowardLocation, 255, 9, NoVariant, 750, 1200, NoGroup, 169, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 122, POINT_XZ(1963, 3893)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 98, POINT_XZ(1963, 3893)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 110, POINT_XZ(1963, 3893)},
    {TowardPoint, 210, NoVariant, NoVariant, 750, 1200, 1, 68, POINT_XZ(4318, 2221)},
    // 20
    {TowardPoint, 255, 9, NoVariant, 450, 600, NoGroup, 56, POINT_XZ(4318, 2221)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 80, POINT_XZ(4318, 2221)},
    {TowardPoint, 210, NoVariant, NoVariant, 750, 1200, 1, 68, POINT_XZ(1287, 1726)},
    {TowardPoint, 255, 9, NoVariant, 450, 600, NoGroup, 56, POINT_XZ(1287, 1726)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 80, POINT_XZ(1287, 1726)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 122, POINT_XZ(2156, 2283)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 98, POINT_XZ(2156, 2283)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 110, POINT_XZ(2156, 2283)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 122, POINT_XZ(1930, 2170)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 98, POINT_XZ(1930, 2170)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 110, POINT_XZ(1930, 2170)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 122, POINT_XZ(1865, 2000)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 98, POINT_XZ(1865, 2000)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 110, POINT_XZ(1865, 2000)},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 122, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, 9, NoVariant, 750, 1200, NoGroup, 98, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, 8, NoVariant, 600, 900, NoGroup, 110, POINT_XZ(1815, 2101)},
    {TowardPoint, 210, NoVariant, NoVariant, 750, 1200, 1, 139, POINT_XZ(4636, 3180)},
    {TowardPoint, 255, 9, NoVariant, 450, 600, NoGroup, 149, POINT_XZ(4636, 3180)},
    {TowardLocation, 210, NoVariant, NoVariant, 750, 1200, 1, 68, 0},
    // 40
    {TowardLocation, 255, 9, NoVariant, 450, 600, NoGroup, 56, 0},
    {TowardLocation, 255, 8, NoVariant, 600, 900, NoGroup, 80, 0},
};

static Branch branches21[7] = {
    {49, 7}, {134, 154}, {210, 194}, {164, 154}, {179, 154}, {128, 104},
    {62, 92},
};

static Target targets21[7] = {
    // 0
    {TowardLocation, NoVariant, 14, 0}, {TowardLocation, 10, 0, 0},
    {TowardLocation, NoVariant, 86, 0}, {TowardLocation, 10, 159, 0},
    {TowardLocation, NoVariant, 184, 0}, {TowardLocation, 10, 116, 0},
    {TowardLocation, 10, 74, 0},
};

static ActionGroup groups21[2] = {
    {1, 0, 62}, {1, 0, 214},
};

static u8 actions21[4] = {
     11,
};

static u8 weights21[216] = {
    /*    0 */   0,   0,   0,  70,   0,  10,  20,   0,   0,   0,  50,   0,   0,  50,   0,   0,
    /*   16 */   0,  35,   0,  15,  50,   0,  15,   0,  30,   0,  20,  35,   5,   0,   0,  60,
    /*   32 */   0,  10,  25,  10,   5,   0,  25,  20,   0,  40,  10,   0,   0,  15,   0,  15,
    /*   48 */  60,  20,  35,  25,  20,   0,   0,   0,  35,  25,   0,  15,   0,  25,  40,  35,
    /*   64 */   0,  25,   0,   0,  40,  15,   0,  15,   0,  30,   0,   0,   0,  80,  20,   0,
    /*   80 */  15,  30,   0,  35,   0,  20,  20,   0,   0,  80,   0,   0,  15,   0,   0,  75,
    /*   96 */  10,   0,  10,  15,   0,  50,   0,  25,  15,   0,   0,  45,  40,   0,  20,   0,
    /*  112 */   0,  60,   0,  20,   0,   0,   0, 100,   0,   0,  20,  10,   0,  45,   0,  25,
    /*  128 */  25,  25,   0,  25,   0,  25,  55,  25,   0,  20,   0,  55,  30,   0,  15,   0,
    /*  144 */   0,   5,   0,  70,  25,  60,   0,   0,  15,  25,  15,   0,   0,  55,  30,   0,
    /*  160 */   0,   0,  75,  25,  15,   5,  10,  40,  30,  25,   0,   0,  45,  30,  25,  10,
    /*  176 */   0,  40,  25,  15,   5,   0,  50,  30,  60,   0,   0,  40,   0,  10,   0,   0,
    /*  192 */  45,  45,  15,   0,  85,   0,  20,   0,  60,  20,  10,   0,  50,  40,  20,   0,
    /*  208 */  55,  25,  25,   0,  50,  25,  45,
};

static s16 locations21[14] = {
    164, 163, 147, 145, 144, 143, 142, 139, 138, 151, 120, 121, 141, 155,
};

// Slot 22, resident 22
static Rule rules22[20] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 12, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 13, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 14, 8},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 16, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 19, 14},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 17, 16},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 18, 18},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 2, 4, 2, 22},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 15, 26},
    {LocationFlag1, 0, 0x3F, 0, 0, 4, 0, 30},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 34},
    {CheckLocations, 0, 0x3F, 0, 2, 4, 0, 37},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 4, 41},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 5, 45},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 7, 49},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 11, 53},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 8, 57},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 9, 61},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 10, 65},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 6, 69},
};

static Command commands22[73] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 3},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 2}, {MoveCommand, 5},
    {MoveCommand, 6}, {BranchCommand, 3}, {MoveCommand, 7}, {BranchCommand, 3},
    // 16
    {MoveCommand, 8}, {BranchCommand, 3}, {MoveCommand, 9}, {TargetCommand, 0},
    {BranchCommand, 4}, {MoveCommand, 10}, {MoveCommand, 11}, {TargetCommand, 0},
    {BranchCommand, 4}, {MoveCommand, 10}, {MoveCommand, 12}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 10}, {MoveCommand, 13}, {TargetCommand, 0},
    // 32
    {BranchCommand, 0}, {MoveCommand, 10}, {MoveCommand, 14}, {MoveCommand, 15},
    {BranchCommand, 5}, {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 6},
    {MoveCommand, 10}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 4},
    {MoveCommand, 10}, {MoveCommand, 18}, {TargetCommand, 0}, {BranchCommand, 2},
    // 48
    {MoveCommand, 19}, {MoveCommand, 20}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 21}, {MoveCommand, 22}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 23}, {MoveCommand, 24}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 25}, {MoveCommand, 26}, {TargetCommand, 0}, {BranchCommand, 2},
    // 64
    {MoveCommand, 27}, {MoveCommand, 28}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 29}, {MoveCommand, 30}, {TargetCommand, 0}, {BranchCommand, 0},
    {MoveCommand, 31},
};

static Move moves22[32] = {
    // 0
    {TowardPoint, 150, NoVariant, NoVariant, 270, 420, 0, 8, POINT_XZ(1298, 931)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 16, POINT_XZ(1298, 931)},
    {TowardPoint, 150, NoVariant, NoVariant, 120, 420, 2, 44, POINT_XZ(29, -81)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 16, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(-204, 2111)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 64, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 64, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 64, POINT_XZ(1854, 3457)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 420, 3, 28, 19},
    {TowardLocation, 16, NoVariant, NoVariant, 30, 31, 1, 16, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 420, 3, 28, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 270, 420, 0, 8, POINT_XZ(2244, 1684)},
    {TowardLocation, 150, NoVariant, NoVariant, 270, 420, 0, 8, 0},
    {TowardPoint, 255, 9, NoVariant, 480, 1800, NoGroup, 58, POINT_XZ(0, -49)},
    {TowardPoint, 150, 23, NoVariant, 150, 450, NoGroup, 61, POINT_XZ(0, -49)},
    {TowardLocation, 255, NoVariant, NoVariant, 420, 870, 3, 32, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 420, 3, 28, 10},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(4318, 2221)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(4318, 2221)},
    // 20
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(1287, 1726)},
    {TowardLocation, 16, NoVariant, NoVariant, 30, 31, 1, 36, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(2156, 2283)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(2156, 2283)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(1930, 2170)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(1930, 2170)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(1865, 2000)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(1865, 2000)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 3, 0, POINT_XZ(1815, 2101)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 36, POINT_XZ(1815, 2101)},
    {TowardPoint, 150, NoVariant, NoVariant, 270, 420, 0, 8, POINT_XZ(4636, 3180)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 16, POINT_XZ(4636, 3180)},
};

static Branch branches22[7] = {
    {12, 0}, {48, 0}, {40, 0}, {52, 4}, {24, 0}, {55, 52},
    {20, 0},
};

static Target targets22[1] = {
    {TowardLocation, NoVariant, 4, 0},
};

static ActionGroup groups22[4] = {
    {1, 0, 40}, {1, 0, 4}, {1, 0, 28}, {1, 0, 36},
};

static u8 actions22[4] = {
      8,
};

static u8 weights22[68] = {
    /*    0 */  50,   0,   0,  50, 100,   0,   0,   0,  10,   0,  25,  65,  60,   0,  15,  25,
    /*   16 */   0, 100,   0,   0,  55,   0,  15,  30,  25,   0,  30,  45,  15,   0,  20,  65,
    /*   32 */  50,   0,  10,  40,  40,  60,   0,   0,  30,   0,  20,  50,  60,   0,  20,  20,
    /*   48 */  50,   0,  35,  15,  75,  25,   0,  50,  10,  40,  50,  30,  20,  40,  25,  35,
    /*   64 */  85,  15,
};

static s16 locations22[20] = {
    153, 160, 124,  47,  65, 138, 163, 139, 143, 144, 145, 142, 155,  47, 141, 152,
    121, 137,  54, 120,
};

// Slot 23, resident 23
static Rule rules23[19] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 14, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 15, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 16, 8},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 17, 10},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 18, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 13, 14},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 2, 4, 2, 18},
    {LocationFlag1, 0, 0x3F, 0, 0, 4, 0, 22},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 12, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 4, 33},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 5, 37},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 7, 41},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 11, 45},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 8, 49},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 9, 53},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 10, 57},
    {CheckLocations, 0, 0x3F, 0, 2, 4, 0, 61},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 6, 65},
};

static Command commands23[69] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 3},
    {MoveCommand, 4}, {BranchCommand, 2}, {MoveCommand, 5}, {BranchCommand, 2},
    {MoveCommand, 6}, {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 0},
    // 16
    {BranchCommand, 3}, {MoveCommand, 8}, {MoveCommand, 9}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 10}, {MoveCommand, 11}, {TargetCommand, 0},
    {BranchCommand, 4}, {MoveCommand, 8}, {MoveCommand, 12}, {MoveCommand, 13},
    {BranchCommand, 5}, {MoveCommand, 14}, {TargetCommand, 0}, {BranchCommand, 6},
    // 32
    {MoveCommand, 8}, {MoveCommand, 15}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 8}, {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 8}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 4},
    {MoveCommand, 8}, {MoveCommand, 18}, {TargetCommand, 0}, {BranchCommand, 1},
    // 48
    {MoveCommand, 19}, {MoveCommand, 20}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 21}, {MoveCommand, 22}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 23}, {MoveCommand, 24}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 25}, {MoveCommand, 26}, {TargetCommand, 0}, {BranchCommand, 1},
    // 64
    {MoveCommand, 27}, {MoveCommand, 28}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 29},
};

static Move moves23[30] = {
    // 0
    {TowardPoint, 150, NoVariant, NoVariant, 120, 420, 0, 48, POINT_XZ(29, -81)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 20, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(-204, 2111)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 900, 3, 68, POINT_XZ(2195, 2955)},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 900, 3, 68, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 240, 900, 3, 68, POINT_XZ(2491, 2983)},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 300, NoGroup, 28, 22},
    {TowardLocation, 16, NoVariant, NoVariant, 30, 31, 1, 20, 0},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 300, 4, 28, 0},
    {TowardLocation, 16, NoVariant, NoVariant, 30, 31, NoGroup, 20, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 240, 570, 5, 40, 0},
    {TowardPoint, 255, 8, NoVariant, 600, 1800, NoGroup, 56, POINT_XZ(0, -49)},
    {TowardPoint, 120, 22, NoVariant, 120, 450, NoGroup, 59, POINT_XZ(0, -49)},
    {TowardLocation, 255, NoVariant, NoVariant, 420, 870, 2, 32, 0},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 300, NoGroup, 28, 10},
    {TowardLocation, 60, NoVariant, NoVariant, 60, 300, NoGroup, 28, 12},
    {TowardPoint, 210, NoVariant, NoVariant, 240, 570, 5, 40, POINT_XZ(4318, 2221)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(2156, 2283)},
    // 20
    {AwayFromPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(1815, 2101)},
    {AwayFromPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, NoVariant, NoVariant, 420, 870, 2, 4, POINT_XZ(4636, 3180)},
    {TowardPoint, 16, NoVariant, NoVariant, 30, 31, 1, 12, POINT_XZ(4636, 3180)},
    {TowardLocation, 255, NoVariant, NoVariant, 420, 870, 2, 4, 0},
    {TowardLocation, 16, NoVariant, NoVariant, 30, 31, 1, 12, 0},
};

static Branch branches23[7] = {
    {52, 24}, {8, 0}, {70, 0}, {36, 0}, {44, 0}, {65, 62},
    {16, 24},
};

static Target targets23[1] = {
    {TowardLocation, NoVariant, 0, 0},
};

static ActionGroup groups23[6] = {
    {1, 0, 28}, {1, 0, 0}, {1, 0, 44}, {1, 0, 73}, {1, 0, 24},
    {1, 0, 72},
};

static u8 actions23[4] = {
      7,
};

static u8 weights23[76] = {
    /*    0 */ 100,   0,   0,   0,  30,   0,  20,  50,  30,   0,  30,  40,  35,  50,  15,   0,
    /*   16 */  25,   0,  15,  60,   0, 100,   0,   0,  50,   0,   0,  50,  15,  65,  20,   0,
    /*   32 */  25,   0,  25,  50,   0,   0,  40,  60,  15,   0,  35,  50,  40,   0,  15,  45,
    /*   48 */  50,   0,  25,  25,  60,   0,  20,  20,  50,  35,  15,  25,  15,  60,  50,  50,
    /*   64 */   0,  45,  30,  25,  80,  20,  60,  40,  55,  65,
};

static s16 locations23[20] = {
    163, 164, 125,  47,  65,  66, 147, 138, 143, 144, 145, 142, 153,  51,  47, 141,
     86, 121, 120,
};

// Slot 24, resident 24
static Rule rules24[14] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 11, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 14, 6},
    {CheckLocations, 0, 0x3F, 0, 3, 3, 0, 9},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 13, 15},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 18},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 10, 21},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 22},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 25},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 28},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 9, 31},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 34},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 3, 37},
};

static Command commands24[40] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 2}, {TargetCommand, 0},
    {BranchCommand, 1}, {MoveCommand, 3}, {TargetCommand, 0}, {BranchCommand, 2},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 5},
    // 16
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 6}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 7}, {MoveCommand, 8}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 9}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 10}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 11},
    // 32
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 12}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 13}, {TargetCommand, 0}, {BranchCommand, 3},
};

static Move moves24[14] = {
    // 0
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 18, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 18, POINT_XZ(2491, 2983)},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 300, NoGroup, 15, 22},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 450, NoGroup, 9, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 300, NoGroup, 15, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(2244, 1684)},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 6, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(4318, 2221)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(2156, 2283)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(1930, 2170)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(1865, 2000)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(1815, 2101)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 3, POINT_XZ(4636, 3180)},
};

static Branch branches24[4] = {
    {21, 6}, {12, 6}, {24, 6}, {0, 6},
};

static Target targets24[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static u8 weights24[28] = {
    /*    0 */  30,  50,  20,  10,  40,  50, 100,   0,   0,  20,  60,  20,  40,  20,  40,  20,
    /*   16 */  50,  30,  50,   0,  50,  80,   0,  20,  30,  40,  30,
};

static s16 locations24[16] = {
    161,  70,  46, 164, 163, 145, 138, 142, 143, 144, 165, 120, 121, 152,  51,
};

// Slot 25, resident 25
static Rule rules25[16] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 2, 13, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 12, 2},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 11, 4},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 10, 6},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 9, 8},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 14, 11},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 14},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 17},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 20},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 23},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 32},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 35},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 38},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 41},
};

static Command commands25[44] = {
    // 0
    {MoveCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1}, {BranchCommand, 0},
    {MoveCommand, 2}, {BranchCommand, 0}, {MoveCommand, 3}, {BranchCommand, 0},
    {MoveCommand, 4}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 5},
    {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 6}, {TargetCommand, 0},
    // 16
    {BranchCommand, 2}, {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 1},
    {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 9},
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 10}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 11}, {TargetCommand, 0}, {BranchCommand, 3},
    // 32
    {MoveCommand, 12}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 13},
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 14}, {TargetCommand, 0},
    {BranchCommand, 3}, {MoveCommand, 15}, {TargetCommand, 0}, {BranchCommand, 3},
};

static Move moves25[16] = {
    // 0
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 23, POINT_XZ(2241, 2967)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 23, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 1350, NoGroup, 23, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 23, POINT_XZ(1854, 3457)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 450, NoGroup, 9, 19},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 450, NoGroup, 9, POINT_XZ(39, -68)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 300, NoGroup, 15, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 450, NoGroup, 9, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(2244, 1684)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, 0},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(4318, 2221)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 3, POINT_XZ(4636, 3180)},
};

static Branch branches25[4] = {
    {21, 6}, {12, 6}, {18, 6}, {0, 6},
};

static Target targets25[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static u8 weights25[28] = {
    /*    0 */  30,  50,  20,  40,  40,  20, 100,   0,   0,  40,  45,  15,  45,  40,  15,  25,
    /*   16 */  30,  45,  35,  45,  20,  60,  40,  80,  20,
};

static s16 locations25[16] = {
     46, 161, 163, 138, 142, 143, 144, 145, 152,  54, 137, 120, 121,  85,  70,
};

// Slot 26, resident 26
static Rule rules26[28] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 3, 18, 0},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 3},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 19, 6},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 20, 9},
    {CheckLocations, 0, 0x3F, 0, 1, 7, 21, 12},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 22, 19},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 23, 22},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 24, 24},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 25, 26},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 26, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 16, 32},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 17, 35},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 38},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 15, 41},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 8, 44},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 47},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 7, 50},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 6, 51},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 54},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 57},
    // 20
    {CheckLocations, 0, 0x3F, 0, 1, 3, 9, 60},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 13, 63},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 14, 66},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 10, 69},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 11, 72},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 12, 75},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 78},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 81},
};

static Command commands26[84] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 2}, {TargetCommand, 0},
    {BranchCommand, 1}, {MoveCommand, 3}, {TargetCommand, 1}, {BranchCommand, 2},
    {MoveCommand, 4}, {MoveCommand, 5}, {BranchCommand, 3}, {MoveCommand, 6},
    // 16
    {MoveCommand, 7}, {MoveCommand, 8}, {BranchCommand, 4}, {MoveCommand, 9},
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 10}, {BranchCommand, 5},
    {MoveCommand, 11}, {BranchCommand, 5}, {MoveCommand, 12}, {TargetCommand, 1},
    {BranchCommand, 6}, {MoveCommand, 13}, {TargetCommand, 1}, {BranchCommand, 6},
    // 32
    {MoveCommand, 14}, {TargetCommand, 1}, {BranchCommand, 6}, {MoveCommand, 15},
    {TargetCommand, 2}, {BranchCommand, 7}, {MoveCommand, 16}, {TargetCommand, 1},
    {BranchCommand, 6}, {MoveCommand, 17}, {TargetCommand, 1}, {BranchCommand, 6},
    {MoveCommand, 18}, {TargetCommand, 3}, {BranchCommand, 8}, {MoveCommand, 19},
    // 48
    {TargetCommand, 3}, {BranchCommand, 8}, {MoveCommand, 20}, {MoveCommand, 21},
    {TargetCommand, 1}, {BranchCommand, 6}, {MoveCommand, 22}, {TargetCommand, 0},
    {BranchCommand, 1}, {MoveCommand, 23}, {TargetCommand, 1}, {BranchCommand, 6},
    {MoveCommand, 24}, {TargetCommand, 1}, {BranchCommand, 6}, {MoveCommand, 25},
    // 64
    {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 26}, {TargetCommand, 0},
    {BranchCommand, 0}, {MoveCommand, 27}, {TargetCommand, 3}, {BranchCommand, 8},
    {MoveCommand, 28}, {TargetCommand, 3}, {BranchCommand, 8}, {MoveCommand, 29},
    {TargetCommand, 3}, {BranchCommand, 8}, {MoveCommand, 30}, {TargetCommand, 3},
    // 80
    {BranchCommand, 8}, {MoveCommand, 31}, {TargetCommand, 0}, {BranchCommand, 0},
};

static Move moves26[32] = {
    // 0
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, POINT_XZ(1298, 931)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 900, NoGroup, 82, 23},
    {TowardPoint, 120, NoVariant, NoVariant, 120, 150, NoGroup, 88, POINT_XZ(29, -81)},
    {TowardPoint, 60, NoVariant, NoVariant, 60, 90, NoGroup, 0, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 450, NoGroup, 42, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, 9, 7, 600, 900, NoGroup, 28, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, 7, 7, 210, 1200, NoGroup, 14, POINT_XZ(-204, 2111)},
    {TowardPoint, 240, 11, NoVariant, 240, 450, NoGroup, 21, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 106, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 106, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 22},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 19},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 6},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 240, NoGroup, 94, POINT_XZ(39, -68)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 11},
    {TowardPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, POINT_XZ(2244, 1684)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, 0},
    // 20
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 49, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 10},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 900, NoGroup, 82, 21},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 12},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 58, 4},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, POINT_XZ(4318, 2221)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, POINT_XZ(1287, 1726)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 150, NoVariant, NoVariant, 150, 900, NoGroup, 79, POINT_XZ(1815, 2101)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 76, POINT_XZ(4636, 3180)},
};

static Branch branches26[9] = {
    {52, 49}, {55, 49}, {91, 67}, {35, 0}, {7, 0}, {85, 49},
    {61, 85}, {97, 103}, {73, 67},
};

static Target targets26[4] = {
    // 0
    {TowardLocation, NoVariant, 49, 0}, {TowardLocation, NoVariant, 64, 0},
    {TowardLocation, NoVariant, 100, 0}, {TowardLocation, NoVariant, 70, 0},
};

static u8 weights26[108] = {
    /*    0 */   0,   0,   0, 100,   0,   0,   0,   0,  50,   0,  25,   0,   0,  25,   0,   0,
    /*   16 */   0,   0,  80,  20,   0,   0, 100,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    /*   32 */  98,   2,   0,   0,  60,  40,   0,   0,   0,   0,   0,  25,   0,  25,   0,   0,
    /*   48 */  50, 100,   0,   0,  40,  25,  35,  40,  20,  40,  20,  45,  35,  20,   0,  80,
    /*   64 */  80,  20,   0,  25,  75,   0,  90,  10,   0,  20,  50,  30,  70,  10,  20,  50,
    /*   80 */  35,  15,  95,   5,   0,  65,  35,   0,  10,  45,  45,  10,  20,  70,  20,  65,
    /*   96 */  15,  10,  50,  40,  60,  40,   0,  55,  45,   0,  70,  30,
};

static s16 locations26[28] = {
    154, 157,  66,  50, 145, 163,  65, 165, 152,  76, 142, 143, 144, 138, 139,  68,
     72,  70, 155,  49,  47,  84, 141, 121, 120,  51,  54,
};

// Slot 27, resident 27
static Rule rules27[12] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 8, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 7, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 6, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 9, 9},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 11},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 14},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 17},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 3, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 23},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 1, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 0, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 32},
};

static Command commands27[35] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 3},
    {BranchCommand, 2}, {MoveCommand, 4}, {BranchCommand, 2}, {MoveCommand, 5},
    {TargetCommand, 1}, {BranchCommand, 3}, {MoveCommand, 6}, {TargetCommand, 1},
    // 16
    {BranchCommand, 3}, {MoveCommand, 7}, {TargetCommand, 1}, {BranchCommand, 4},
    {MoveCommand, 8}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 9},
    {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 10}, {TargetCommand, 1},
    {BranchCommand, 1}, {MoveCommand, 11}, {TargetCommand, 1}, {BranchCommand, 1},
    // 32
    {MoveCommand, 12}, {TargetCommand, 1}, {BranchCommand, 4},
};

static Move moves27[13] = {
    // 0
    {TowardPoint, 150, NoVariant, NoVariant, 150, 210, NoGroup, 8, POINT_XZ(-47, -80)},
    {TowardPoint, 180, 7, NoVariant, 540, 1200, NoGroup, 16, POINT_XZ(-47, -80)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 32, POINT_XZ(-204, 2111)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 41, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 41, POINT_XZ(2491, 2983)},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 38, 22},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 38, 0},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 900, NoGroup, 26, 0},
    {AwayFromPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 32, POINT_XZ(2156, 2283)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 32, POINT_XZ(1930, 2170)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 32, POINT_XZ(1865, 2000)},
    {AwayFromPoint, 255, NoVariant, NoVariant, 450, 900, NoGroup, 32, POINT_XZ(1815, 2101)},
    {TowardPoint, 210, NoVariant, NoVariant, 210, 900, NoGroup, 26, POINT_XZ(4636, 3180)},
};

static Branch branches27[5] = {
    {12, 0}, {29, 23}, {43, 23}, {35, 23}, {20, 23},
};

static Target targets27[2] = {
    {TowardLocation, NoVariant, 4, 0}, {TowardLocation, NoVariant, 23, 0},
};

static u8 weights27[48] = {
    /*    0 */   0,   0,   0, 100,  40,   0,   0,  60,  15,  25,  10,  50,  25,  20,  15,  40,
    /*   16 */   0,  30,  20,  50,  10,  40,  50, 100,   0,   0,  55,  30,  15,  50,  25,  25,
    /*   32 */  45,  40,  15,  15,  30,  55,  15,  55,  30,  65,  35,  50,  50,
};

static s16 locations27[10] = {
    145, 144, 143, 142, 164,  51, 121, 141,  75, 120,
};

// Slot 28, resident 28
static Rule rules28[11] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 2, 10, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 9, 2},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 8, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 7, 6},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 2, 10},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 13},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 16},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 6, 19},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 5, 20},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 23},
    {CheckLocations, 0, 0x3F, 0, 2, 3, 0, 26},
};

static Command commands28[29] = {
    // 0
    {MoveCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 2}, {BranchCommand, 1}, {MoveCommand, 3}, {TargetCommand, 0},
    {BranchCommand, 2}, {MoveCommand, 4}, {MoveCommand, 5}, {TargetCommand, 1},
    {BranchCommand, 3}, {MoveCommand, 6}, {TargetCommand, 1}, {BranchCommand, 4},
    // 16
    {MoveCommand, 7}, {TargetCommand, 1}, {BranchCommand, 5}, {MoveCommand, 8},
    {MoveCommand, 9}, {TargetCommand, 1}, {BranchCommand, 4}, {MoveCommand, 10},
    {TargetCommand, 1}, {BranchCommand, 5}, {MoveCommand, 11}, {TargetCommand, 1},
    {BranchCommand, 5},
};

static Move moves28[12] = {
    // 0
    {TowardPoint, 90, NoVariant, NoVariant, 90, 120, NoGroup, 47, POINT_XZ(2195, 2955)},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 900, NoGroup, 23, POINT_XZ(2266, 2986)},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 900, NoGroup, 23, POINT_XZ(2491, 2983)},
    {TowardLocation, 210, NoVariant, NoVariant, 210, 300, NoGroup, 16, 0},
    {TowardLocation, 240, 7, NoVariant, 240, 1200, NoGroup, 8, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 120, 180, NoGroup, 41, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, NoGroup, 38, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 900, NoGroup, 20, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 26, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, NoGroup, 38, 4},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 900, NoGroup, 20, POINT_XZ(4318, 2221)},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 900, NoGroup, 20, POINT_XZ(4636, 3180)},
};

static Branch branches28[6] = {
    {47, 26}, {49, 26}, {12, 0}, {44, 23}, {35, 23}, {32, 29},
};

static Target targets28[2] = {
    {TowardLocation, NoVariant, 4, 0}, {TowardLocation, NoVariant, 26, 0},
};

static u8 weights28[52] = {
    /*    0 */  50,   0,   0,  50,  25,   0,   0,  75,  30,   0,  20,  50,  15,  20,   5,  60,
    /*   16 */  10,  25,  25,  40,  40,  35,  25,  75,  25,   0, 100,   0,   0,  50,  50,   0,
    /*   32 */  50,  15,  35,  35,  50,  15,  45,  25,  30,  20,  40,  40,  20,  45,  35,  20,
    /*   48 */  80,  65,  35,
};

static s16 locations28[12] = {
    164, 163,  46,  55, 138,  76, 165, 162, 120, 121,  86,
};

// Slot 29, resident 29
static Rule rules29[10] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 2, 7, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 6, 2},
    {CheckLocations, 0, 0x3F, 0, 1, 5, 8, 4},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 5, 9},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 3, 11},
    {CheckLocations, 0, 0x3F, 0, 2, 4, 0, 15},
    {LocationFlag0, 0, 0x3F, 0, 0, 3, 0, 19},
    {LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 22},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 2, 25},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 4, 26},
};

static Command commands29[29] = {
    // 0
    {MoveCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1}, {BranchCommand, 0},
    {MoveCommand, 2}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 3},
    {MoveCommand, 4}, {MoveCommand, 5}, {BranchCommand, 0}, {MoveCommand, 6},
    {TargetCommand, 1}, {BranchCommand, 2}, {MoveCommand, 7}, {MoveCommand, 8},
    // 16
    {TargetCommand, 1}, {BranchCommand, 2}, {MoveCommand, 7}, {MoveCommand, 9},
    {TargetCommand, 2}, {BranchCommand, 3}, {MoveCommand, 10}, {TargetCommand, 2},
    {BranchCommand, 4}, {MoveCommand, 11}, {MoveCommand, 12}, {TargetCommand, 2},
    {BranchCommand, 4},
};

static Move moves29[13] = {
    // 0
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 64, POINT_XZ(2266, 2986)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 64, POINT_XZ(2491, 2983)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 20, 0},
    {TowardLocation, 255, 8, NoVariant, 360, 1800, NoGroup, 10, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 150, 450, NoGroup, 5, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 64, POINT_XZ(1854, 3457)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 42, 19},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 600, NoGroup, 38, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 42, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, NoGroup, 61, 0},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 900, NoGroup, 58, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 49, 0},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 900, NoGroup, 58, POINT_XZ(4636, 3180)},
};

static Branch branches29[5] = {
    {66, 49}, {15, 25}, {34, 30}, {52, 55}, {52, 46},
};

static Target targets29[3] = {
    {TowardLocation, NoVariant, 0, 0}, {TowardLocation, NoVariant, 20, 0},
    {TowardLocation, NoVariant, 49, 0},
};

static u8 weights29[68] = {
    /*    0 */   0,   0,   0,  80,  20,   0,  45,   0,  45,  10,   0,  30,  25,  30,  15,   0,
    /*   16 */  25,  15,  35,  25,   0,   0,   0, 100,   0,   0,  30,   0,  40,  30,   0,  75,
    /*   32 */   0,  25,   0,  35,  40,  25,   0,  45,  30,  25,   0,   0, 100,   0,   0, 100,
    /*   48 */   0, 100,   0,   0,  35,  50,  15,  75,  25,   0,  25,  60,  15,  45,  25,  30,
    /*   64 */  85,  15,  50,  50,
};

static s16 locations29[10] = {
     44,  70, 165,  54, 163, 137, 120, 121, 158,
};

// Slot 30, resident 30
static Rule rules30[6] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 6, 0, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 1, 6},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 2, 9},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 1, 4, 0, 13},
    {LocationFlag1, 0, 0x3F, 0, 0, 5, 0, 17},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 3, 22},
};

static Command commands30[26] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {TargetCommand, 1}, {MoveCommand, 2}, {MoveCommand, 3}, {BranchCommand, 1},
    {MoveCommand, 4}, {MoveCommand, 5}, {TargetCommand, 2}, {BranchCommand, 2},
    {MoveCommand, 6}, {MoveCommand, 7}, {TargetCommand, 3}, {BranchCommand, 3},
    // 16
    {MoveCommand, 8}, {MoveCommand, 9}, {TargetCommand, 4}, {BranchCommand, 4},
    {MoveCommand, 10}, {TargetCommand, 5}, {MoveCommand, 11}, {TargetCommand, 2},
    {BranchCommand, 2}, {MoveCommand, 12},
};

static Move moves30[13] = {
    // 0
    {TowardPoint, 60, NoVariant, NoVariant, 60, 90, NoGroup, 24, POINT_XZ(29, -81)},
    {TowardLocation, 150, 8, NoVariant, 150, 300, NoGroup, 18, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 270, 600, 0, 12, POINT_XZ(29, -81)},
    {TowardPoint, 180, NoVariant, NoVariant, 300, 600, 1, 97, POINT_XZ(2266, 2986)},
    {TowardLocation, 255, 8, NoVariant, 300, 450, NoGroup, 103, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 300, 600, 1, 89, 0},
    {TowardLocation, 75, 8, NoVariant, 75, 300, NoGroup, 69, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 210, 450, 2, 93, 0},
    {TowardLocation, 150, 8, NoVariant, 150, 600, NoGroup, 65, 0},
    {TowardLocation, 120, NoVariant, NoVariant, 180, 450, 0, 41, 0},
    {TowardLocation, 150, 8, NoVariant, 150, 1200, NoGroup, 36, 0},
    {TowardPoint, 180, NoVariant, NoVariant, 300, 600, 1, 89, POINT_XZ(4636, 3180)},
    {TowardLocation, 255, 8, NoVariant, 300, 450, NoGroup, 69, 0},
};

static Branch branches30[5] = {
    {30, 0}, {100, 106}, {81, 56}, {73, 85}, {46, 56},
};

static Target targets30[6] = {
    // 0
    {TowardLocation, NoVariant, 6, 0}, {TowardLocation, 7, 6, 0},
    {TowardLocation, NoVariant, 61, 0}, {TowardLocation, NoVariant, 77, 0},
    {TowardLocation, NoVariant, 51, 0}, {TowardLocation, 7, 51, 0},
};

static ActionGroup groups30[3] = {
    {1, 0, 69}, {1, 0, 85}, {1, 0, 109},
};

static u8 actions30[4] = {
     10,
};

static u8 weights30[112] = {
    /*    0 */   0,  20,   0,  40,   0,  40,   0,   0,   0,  50,   0,  50,   0,  20,  15,  25,
    /*   16 */   0,  40,   0,  20,  20,  20,  30,  10,   0,  20,  40,  15,   0,  25,   0,  10,
    /*   32 */  25,  40,   0,  25,  15,  10,   0,  15,  60,  10,  20,   5,  40,  25,  15,  10,
    /*   48 */  10,  40,  25,  25,   0,   0,  75,   0,  30,   0,   0,  70,   0, 100,   0,   0,
    /*   64 */   0,  30,  60,   0,  10,  20,  70,   0,  10,   0,  25,   5,  70,  80,   0,   0,
    /*   80 */  20,  30,  20,  25,  25,  45,   0,   0,  55,  20,  25,  30,  25,  25,  45,   5,
    /*   96 */  25,  30,  30,  40,  40,  25,  35,  50,   0,  50,  30,   0,  70,  35,
};

static s16 locations30[4] = {
     47, 121, 158, 164,
};

// Slot 31, resident 31
static Rule rules31[20] = {
    // 0
    {CheckLocations, 0, 0x01, 1, 1, 4, 3, 0},
    {CheckLocations, 0, 0x3E, 1, 1, 4, 3, 4},
    {CheckLocations, 0, 0x01, 1, 1, 2, 8, 8},
    {CheckLocations, 0, 0x3E, 1, 1, 2, 8, 8},
    {CheckLocations, 0, 0x01, 1, 1, 2, 10, 10},
    {CheckLocations, 0, 0x3E, 1, 1, 2, 10, 10},
    {CheckLocations, 0, 0x3E, 1, 1, 2, 11, 12},
    {CheckLocations, 0, 0x3E, 1, 1, 2, 9, 14},
    {CheckLocations, 0, 0x3E, 1, 1, 4, 7, 16},
    {CheckLocations, 0, 0x3E, 0, 1, 3, 0, 20},
    {CheckLocations | LocationFlag0, 0, 0x01, 1, 1, 4, 3, 23},
    {CheckLocations | LocationFlag0, 0, 0x3E, 1, 2, 3, 0, 27},
    {CheckLocations, 0, 0x3E, 1, 1, 3, 4, 30},
    {LocationFlag1, 0, 0x01, 1, 0, 3, 0, 33},
    {LocationFlag1, 0, 0x3E, 1, 0, 3, 0, 33},
    {CheckLocations, 0, 0x01, 1, 1, 1, 5, 36},
    {CheckLocations, 0, 0x01, 1, 1, 4, 6, 37},
    {CheckLocations, 0, 0x3E, 1, 1, 4, 6, 41},
    {CheckLocations, 0, 0x01, 1, 1, 4, 2, 45},
    {CheckLocations, 0, 0x3E, 1, 1, 4, 2, 49},
};

static Command commands31[53] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 1}, {MoveCommand, 2},
    {MoveCommand, 3}, {BranchCommand, 2}, {MoveCommand, 4}, {BranchCommand, 2},
    {MoveCommand, 5}, {BranchCommand, 2}, {MoveCommand, 6}, {BranchCommand, 2},
    // 16
    {MoveCommand, 7}, {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 8},
    {MoveCommand, 9}, {TargetCommand, 1}, {BranchCommand, 4}, {MoveCommand, 10},
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 11}, {MoveCommand, 12},
    {TargetCommand, 1}, {BranchCommand, 5}, {MoveCommand, 13}, {TargetCommand, 1},
    // 32
    {BranchCommand, 5}, {MoveCommand, 14}, {TargetCommand, 1}, {BranchCommand, 6},
    {MoveCommand, 15}, {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 11}, {MoveCommand, 16}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 8}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 3},
    // 48
    {MoveCommand, 11}, {MoveCommand, 17}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 8},
};

static Move moves31[18] = {
    // 0
    {TowardPoint, 30, NoVariant, NoVariant, 30, 90, NoGroup, 12, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 600, NoGroup, 24, POINT_XZ(29, -81)},
    {TowardPoint, 240, NoVariant, NoVariant, 240, 600, NoGroup, 20, POINT_XZ(29, -81)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 59, POINT_XZ(2195, 2955)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 59, POINT_XZ(2266, 2986)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 59, POINT_XZ(2491, 2983)},
    {TowardPoint, 255, NoVariant, NoVariant, 300, 900, NoGroup, 59, POINT_XZ(1854, 3457)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 12, 19},
    {TowardLocation, 240, NoVariant, NoVariant, 240, 600, NoGroup, 4, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 47, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 12, 0},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 600, NoGroup, 4, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 180, 450, NoGroup, 50, 0},
    {TowardPoint, 180, NoVariant, NoVariant, 180, 450, NoGroup, 50, POINT_XZ(2244, 1684)},
    {TowardLocation, 255, NoVariant, NoVariant, 300, 900, NoGroup, 35, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 41, 0},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 12, 10},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 12, 12},
};

static Branch branches31[7] = {
    {28, 0}, {24, 0}, {61, 41}, {8, 0}, {44, 41}, {53, 56},
    {32, 38},
};

static Target targets31[2] = {
    {TowardLocation, NoVariant, 16, 0}, {TowardLocation, NoVariant, 41, 0},
};

static u8 weights31[64] = {
    /*    0 */   0,  80,   0,  20,   0,  30,  50,  20,   0,  25,  55,  20,   0,  50,  50,   0,
    /*   16 */   0,   0,   0, 100,   0,  20,  20,  60,   0,  20,  30,  50,   0,  20,  40,  40,
    /*   32 */  35,  45,  20,  15,  60,  25,   0, 100,   0, 100,   0,   0,  30,  15,  55,  50,
    /*   48 */  25,  25,  20,  45,  35,  15,  30,  55,  25,  75,   0,  50,  50,  40,  60,
};

static s16 locations31[12] = {
     44,  47,  66,  47, 152, 165,  65,  54,  86, 137, 121, 120,
};

// Slot 32, resident 35
static Rule rules32[1] = {
    {LocationFlag0 | LocationFlag1, 0, 0x3F, 0, 0, 3, 0, 0},
};

static Command commands32[3] = {
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0},
};

static Move moves32[1] = {
    {TowardLocation, 240, NoVariant, NoVariant, 240, 450, NoGroup, 0, 0},
};

static Branch branches32[1] = {
    {3, 9},
};

static Target targets32[1] = {
    {TowardLocation, NoVariant, 6, 0},
};

static u8 weights32[12] = {
     25,  25,  50,  25,  45,  30, 100,   0,   0,  20,  80,   0,
};

// Slot 33, resident 36
static Rule rules33[14] = {
    // 0
    {CheckLocations, 0, 0x3F, 0, 1, 4, 7, 0},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 11, 4},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 10, 7},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 9, 9},
    {CheckLocations, 0, 0x3E, 0, 1, 2, 8, 11},
    {CheckLocations, 0, 0x3E, 0, 1, 4, 12, 13},
    {CheckLocations, 0, 0x3F, 0, 2, 4, 0, 17},
    {CheckLocations | LocationFlag0, 0, 0x3F, 0, 1, 3, 7, 21},
    {CheckLocations, 0, 0x3F, 0, 1, 2, 3, 24},
    {CheckLocations | LocationFlag1, 0, 0x3F, 0, 1, 3, 4, 26},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 5, 29},
    {CheckLocations, 0, 0x3F, 0, 1, 1, 4, 30},
    {CheckLocations, 0, 0x3F, 0, 1, 4, 6, 31},
    {CheckLocations, 0, 0x3F, 0, 1, 3, 2, 35},
};

static Command commands33[38] = {
    // 0
    {MoveCommand, 0}, {TargetCommand, 0}, {BranchCommand, 0}, {MoveCommand, 1},
    {MoveCommand, 2}, {TargetCommand, 1}, {BranchCommand, 1}, {MoveCommand, 3},
    {BranchCommand, 2}, {MoveCommand, 4}, {BranchCommand, 2}, {MoveCommand, 5},
    {BranchCommand, 2}, {MoveCommand, 6}, {TargetCommand, 0}, {BranchCommand, 3},
    // 16
    {MoveCommand, 7}, {MoveCommand, 8}, {TargetCommand, 0}, {BranchCommand, 3},
    {MoveCommand, 9}, {MoveCommand, 10}, {TargetCommand, 1}, {BranchCommand, 1},
    {MoveCommand, 11}, {BranchCommand, 4}, {MoveCommand, 12}, {TargetCommand, 1},
    {BranchCommand, 5}, {MoveCommand, 13}, {MoveCommand, 14}, {MoveCommand, 15},
    // 32
    {TargetCommand, 0}, {BranchCommand, 3}, {MoveCommand, 16}, {MoveCommand, 17},
    {TargetCommand, 1}, {BranchCommand, 5},
};

static Move moves33[18] = {
    // 0
    {TowardPoint, 30, NoVariant, NoVariant, 30, 60, NoGroup, 16, POINT_XZ(29, -81)},
    {TowardPoint, 90, NoVariant, NoVariant, 300, 900, 0, 20, POINT_XZ(29, -81)},
    {TowardLocation, 120, NoVariant, NoVariant, 300, 1200, 1, 55, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 900, 1, 62, POINT_XZ(2266, 2986)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 900, 1, 62, POINT_XZ(2491, 2983)},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 900, 1, 62, POINT_XZ(1854, 3457)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 16, 19},
    {TowardLocation, 180, NoVariant, NoVariant, 210, 600, 2, 4, 19},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 16, 0},
    {TowardLocation, 180, NoVariant, NoVariant, 210, 600, 2, 4, 0},
    {TowardLocation, 150, NoVariant, NoVariant, 240, 900, 3, 49, 0},
    {TowardPoint, 150, NoVariant, NoVariant, 240, 900, 4, 62, POINT_XZ(2285, 1683)},
    {TowardLocation, 150, NoVariant, NoVariant, 180, 750, 5, 37, 0},
    {TowardLocation, 1, NoVariant, NoVariant, 1, 2, NoGroup, 28, 0},
    {TowardPoint, 120, NoVariant, NoVariant, 300, 900, 1, 28, POINT_XZ(2292, 1681)},
    {TowardLocation, 30, NoVariant, NoVariant, 30, 90, NoGroup, 16, 10},
    {TowardLocation, 180, NoVariant, NoVariant, 210, 600, 2, 4, 10},
    {TowardPoint, 150, NoVariant, NoVariant, 180, 750, 5, 37, POINT_XZ(4636, 3180)},
};

static Branch branches33[6] = {
    {24, 0}, {34, 0}, {60, 28}, {12, 0}, {62, 28}, {31, 0},
};

static Target targets33[2] = {
    {TowardLocation, NoVariant, 8, 0}, {TowardLocation, NoVariant, 28, 0},
};

static ActionGroup groups33[6] = {
    {3, 0, 52}, {2, 3, 58}, {3, 0, 46}, {3, 0, 40}, {2, 0, 64},
    {3, 0, 43},
};

static u8 actions33[8] = {
      7,   8,   9,   7,   9,
};

static u8 weights33[68] = {
    /*    0 */   0, 100,   0,   0,   0,  45,  25,  30,   0,   0,   0, 100,   0,  20,  50,  30,
    /*   16 */   0,   0, 100,   0,   0,  20,  30,  50,   0,  20,  40,  40, 100,   0,   0,  40,
    /*   32 */  35,  25,  25,  35,  40,  15,  50,  35,  75,   5,  20,  45,  45,  10,  80,   5,
    /*   48 */  15,  15,  45,  40,  50,  45,   5,  50,  35,  15,  40,  60,  60,  40,  50,  50,
    /*   64 */  60,  10,
};

static s16 locations33[14] = {
     53,  44, 164, 152, 129, 165,  65,  47, 137, 120, 121, 160,  54,
};

#undef POINT_XZ

const Schedule residentMotion[34] = {
    {0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
    {150, rules01, commands01, moves01, branches01, targets01,
     groups01, actions01, weights01, locations01},
    {44, rules02, commands02, moves02, branches02, targets02,
     groups02, actions02, weights02, locations02},
    {62, rules03, commands03, moves03, branches03, targets03,
     groups03, actions03, weights03, locations03},
    {74, rules04, commands04, moves04, branches04, targets04,
     groups04, actions04, weights04, locations04},
    {13, rules05, commands05, moves05, branches05, targets05,
     groups05, actions05, weights05, locations05},
    {12, rules06, commands06, moves06, branches06, targets06,
     NULL, NULL, weights06, locations06},
    {13, rules07, commands07, moves07, branches07, targets07,
     NULL, NULL, weights07, locations07},
    {14, rules08, commands08, moves08, branches08, targets08,
     groups08, actions08, weights08, locations08},
    {43, rules09, commands09, moves09, branches09, targets09,
     groups09, actions09, weights09, locations09},
    {6, rules10, commands10, moves10, branches10, targets10,
     NULL, NULL, weights10, locations10},
    {7, rules11, commands11, moves11, branches11, targets11,
     NULL, NULL, weights11, locations11},
    {21, rules12, commands12, moves12, branches12, targets12,
     NULL, NULL, weights12, locations12},
    {37, rules13, commands13, moves13, branches13, targets13,
     groups13, actions13, weights13, locations13},
    {7, rules14, commands14, moves14, branches14, targets14,
     groups14, actions14, weights14, locations14},
    {14, rules15, commands15, moves15, branches15, targets15,
     NULL, NULL, weights15, locations15},
    {38, rules16, commands16, moves16, branches16, targets16,
     groups16, actions16, weights16, locations16},
    {22, rules17, commands17, moves17, branches17, targets17,
     groups17, actions17, weights17, locations17},
    {10, rules18, commands18, moves18, branches18, targets18,
     groups18, actions18, weights18, locations18},
    {14, rules19, commands19, moves19, branches19, targets19,
     groups19, actions19, weights19, locations19},
    {18, rules20, commands20, moves20, branches20, targets20,
     NULL, NULL, weights20, locations20},
    {15, rules21, commands21, moves21, branches21, targets21,
     groups21, actions21, weights21, locations21},
    {20, rules22, commands22, moves22, branches22, targets22,
     groups22, actions22, weights22, locations22},
    {19, rules23, commands23, moves23, branches23, targets23,
     groups23, actions23, weights23, locations23},
    {14, rules24, commands24, moves24, branches24, targets24,
     NULL, NULL, weights24, locations24},
    {16, rules25, commands25, moves25, branches25, targets25,
     NULL, NULL, weights25, locations25},
    {28, rules26, commands26, moves26, branches26, targets26,
     NULL, NULL, weights26, locations26},
    {12, rules27, commands27, moves27, branches27, targets27,
     NULL, NULL, weights27, locations27},
    {11, rules28, commands28, moves28, branches28, targets28,
     NULL, NULL, weights28, locations28},
    {10, rules29, commands29, moves29, branches29, targets29,
     NULL, NULL, weights29, locations29},
    {6, rules30, commands30, moves30, branches30, targets30,
     groups30, actions30, weights30, locations30},
    {20, rules31, commands31, moves31, branches31, targets31,
     NULL, NULL, weights31, locations31},
    {1, rules32, commands32, moves32, branches32, targets32,
     NULL, NULL, weights32, NULL},
    {14, rules33, commands33, moves33, branches33, targets33,
     groups33, actions33, weights33, locations33},
};
