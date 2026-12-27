#include "dolphin/mtx.h"

struct PetSpawn {
    s32 room;
    Vec position;
    s32 angle;
    s32 id;
};

extern const PetSpawn savedPetSpawns[] = {
    {1, {160.6f, 12.5f, 119.4f}, 0, 43},
    {1, {165.0f, 12.0f, 118.0f}, 0, 43},
};

extern const PetSpawn temporaryPetSpawns[] = {
    {31, {-2.0f, 0.0f, -6.0f}, 0, 41},
    {31, {2.0f, 0.0f, -5.0f}, 0, 42},
    {-1, {0.0f, 0.0f, 0.0f}, 0, 0},
};

struct MotionChoice {
    s32 state;
    s32 minimum;
    s32 maximum;
};

struct MotionTable {
    const MotionChoice* choices;
    const u8* weights;
};

// Every row gives the percentage for each choice, in order. Actors have
// separate weight tables even when two sets of percentages are identical.
extern const MotionChoice petChoices[13] = {
    {0, 20, 20}, {1, 3, 8}, {2, 5, 10}, {3, 15, 30}, {4, 6, 13},
    {5, 1, 2}, {6, 1, 2}, {7, 1, 2}, {8, 1, 2}, {9, 1, 2},
    {10, 1, 2}, {11, 1, 2}, {12, 1, 2},
};

extern const u8 petWeights41[4][13] = {
    {30, 20, 30, 5, 5, 0, 0, 5, 0, 5, 0, 0, 0},
    {0, 20, 30, 20, 5, 0, 5, 0, 10, 0, 5, 5, 0},
    {0, 20, 40, 20, 10, 10, 0, 0, 0, 0, 0, 0, 0},
    {0, 10, 30, 40, 20, 0, 0, 0, 0, 0, 0, 0, 0},
};

extern const u8 petWeights42[4][13] = {
    {30, 20, 30, 5, 5, 0, 0, 5, 0, 5, 0, 0, 0},
    {0, 20, 30, 20, 5, 0, 5, 0, 10, 0, 5, 5, 0},
    {0, 20, 40, 20, 10, 10, 0, 0, 0, 0, 0, 0, 0},
    {0, 10, 30, 40, 20, 0, 0, 0, 0, 0, 0, 0, 0},
};

extern const u8 petWeights43[4][13] = {
    {30, 20, 30, 5, 5, 0, 0, 5, 0, 5, 0, 0, 0},
    {0, 20, 30, 20, 5, 0, 5, 0, 10, 0, 5, 5, 0},
    {0, 20, 40, 20, 10, 10, 0, 0, 0, 0, 0, 0, 0},
    {0, 10, 30, 40, 20, 0, 0, 0, 0, 0, 0, 0, 0},
};

extern const MotionTable petMotions[] = {
    {petChoices, petWeights41[0]},
    {petChoices, petWeights42[0]},
    {petChoices, petWeights43[0]},
};

struct MotionLocation {
    s32 map;
    Vec position;
    u8 flags[8];
};

extern const MotionLocation motionLocations[] = {
    {1, {165.0f, 12.5f, 118.0f}, {0}},
    {1, {166.2f, 12.5f, 119.5f}, {0}},
    {1, {166.2f, 12.5f, 118.0f}, {0, 0, 0, 0, 1}},
    {1, {165.0f, 12.5f, 120.0f}, {0}},
};

// Affinity thresholds at 30, 60 and 80 select one of four rows.
extern const MotionChoice residentChoices[6] = {
    {1, 2, 4}, {2, 2, 4}, {7, 2, 4}, {8, 2, 4}, {10, 2, 4},
    {12, 2, 4},
};

extern const u8 residentWeightsA[4][6] = {
    {15, 5, 5, 5, 50, 20},
    {30, 30, 10, 5, 5, 20},
    {20, 30, 20, 20, 0, 10},
    {10, 30, 20, 30, 0, 10},
};

extern const u8 residentWeightsB[4][6] = {
    {15, 5, 5, 5, 50, 20},
    {30, 30, 10, 5, 5, 20},
    {20, 30, 20, 20, 0, 10},
    {10, 30, 20, 30, 0, 10},
};

extern const MotionTable residentMotions[] = {
    {residentChoices, residentWeightsA[0]},
    {residentChoices, residentWeightsB[0]},
};

extern const MotionChoice fallbackChoices[5] = {
    {19, 2, 4}, {20, 2, 4}, {21, 2, 4}, {22, 2, 4}, {23, 2, 4},
};

extern const u8 fallbackWeightsA[4][5] = {
    {5, 5, 10, 50, 30},
    {20, 30, 20, 10, 20},
    {40, 30, 20, 5, 5},
    {50, 40, 5, 0, 5},
};

extern const u8 fallbackWeightsB[4][5] = {
    {5, 5, 10, 50, 30},
    {20, 30, 20, 10, 20},
    {40, 30, 20, 5, 5},
    {50, 40, 5, 0, 5},
};

extern const MotionTable fallbackMotions[] = {
    {fallbackChoices, fallbackWeightsA[0]},
    {fallbackChoices, fallbackWeightsB[0]},
};

// Movement depends on the schedule, weather and current state.
extern const MotionChoice badWeatherChoices[11] = {
    {1, 3, 5}, {2, 10, 20}, {3, 10, 30}, {4, 10, 30}, {7, 3, 5},
    {8, 3, 5}, {9, 2, 4}, {10, 2, 4}, {24, 2, 4}, {12, 2, 4},
    {13, 2, 4},
};

extern const u8 badWeatherWeightsA[6][11] = {
    {10, 60, 0, 0, 10, 0, 0, 10, 0, 10, 0},
    {5, 10, 20, 30, 0, 5, 20, 0, 0, 0, 10},
    {0, 10, 50, 40, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 40, 50, 0, 0, 0, 0, 10, 0, 0},
    {70, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0},
    {0, 70, 0, 0, 0, 30, 0, 0, 0, 0, 0},
};

extern const u8 badWeatherWeightsB[6][11] = {
    {10, 60, 0, 0, 10, 0, 0, 10, 0, 10, 0},
    {5, 10, 20, 30, 0, 5, 20, 0, 0, 0, 10},
    {0, 10, 50, 40, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 40, 50, 0, 0, 0, 0, 10, 0, 0},
    {70, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0},
    {0, 70, 0, 0, 0, 30, 0, 0, 0, 0, 0},
};

extern const MotionTable badWeatherMotions[] = {
    {badWeatherChoices, badWeatherWeightsA[0]},
    {badWeatherChoices, badWeatherWeightsB[0]},
};

extern const MotionChoice targetFlagsChoices[4] = {
    {19, 2, 4}, {20, 2, 4}, {21, 2, 4}, {23, 2, 4},
};

extern const u8 targetFlagsWeightsA[4][4] = {
    {0, 50, 30, 20},
    {30, 30, 10, 30},
    {60, 30, 5, 5},
    {80, 20, 0, 0},
};

extern const u8 targetFlagsWeightsB[4][4] = {
    {0, 50, 30, 20},
    {30, 30, 10, 30},
    {60, 30, 5, 5},
    {80, 20, 0, 0},
};

extern const MotionTable targetFlagsMotions[] = {
    {targetFlagsChoices, targetFlagsWeightsA[0]},
    {targetFlagsChoices, targetFlagsWeightsB[0]},
};

extern const MotionChoice fairWeatherChoices[10] = {
    {36, 33, 33}, {1, 3, 5}, {2, 10, 20}, {3, 10, 30}, {4, 10, 30},
    {7, 3, 5}, {8, 3, 5}, {9, 2, 4}, {12, 2, 4}, {13, 2, 4},
};

extern const u8 fairWeatherWeightsA[6][10] = {
    {80, 5, 5, 0, 0, 5, 0, 0, 5, 0},
    {0, 50, 10, 5, 5, 0, 5, 20, 0, 5},
    {0, 0, 70, 20, 10, 0, 0, 0, 0, 0},
    {0, 0, 70, 20, 10, 0, 0, 0, 0, 0},
    {0, 80, 0, 0, 0, 20, 0, 0, 0, 0},
    {0, 0, 80, 0, 0, 0, 20, 0, 0, 0},
};

extern const u8 fairWeatherWeightsB[6][10] = {
    {80, 5, 5, 0, 0, 5, 0, 0, 5, 0},
    {0, 50, 10, 5, 5, 0, 5, 20, 0, 5},
    {0, 0, 70, 20, 10, 0, 0, 0, 0, 0},
    {0, 0, 70, 20, 10, 0, 0, 0, 0, 0},
    {0, 80, 0, 0, 0, 20, 0, 0, 0, 0},
    {0, 0, 80, 0, 0, 0, 20, 0, 0, 0},
};

extern const MotionTable fairWeatherMotions[] = {
    {fairWeatherChoices, fairWeatherWeightsA[0]},
    {fairWeatherChoices, fairWeatherWeightsB[0]},
};

extern const MotionChoice unscheduledChoices[12] = {
    {0, 2, 4}, {1, 3, 5}, {2, 10, 20}, {3, 10, 30}, {4, 10, 30},
    {7, 3, 5}, {8, 3, 5}, {9, 2, 4}, {10, 2, 4}, {11, 2, 4},
    {12, 2, 4}, {13, 2, 4},
};

extern const u8 unscheduledWeightsA[7][12] = {
    {30, 20, 20, 0, 0, 10, 0, 0, 10, 0, 10, 0},
    {20, 10, 10, 15, 5, 0, 5, 20, 0, 5, 0, 10},
    {15, 0, 35, 30, 20, 0, 0, 0, 0, 0, 0, 0},
    {10, 0, 30, 40, 20, 0, 0, 0, 0, 0, 0, 0},
    {20, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {30, 50, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0},
    {20, 0, 70, 0, 0, 0, 10, 0, 0, 0, 0, 0},
};

extern const u8 unscheduledWeightsB[7][12] = {
    {30, 20, 20, 0, 0, 10, 0, 0, 10, 0, 10, 0},
    {20, 10, 10, 15, 5, 0, 5, 20, 0, 5, 0, 10},
    {15, 0, 35, 30, 20, 0, 0, 0, 0, 0, 0, 0},
    {10, 0, 30, 40, 20, 0, 0, 0, 0, 0, 0, 0},
    {20, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {30, 50, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0},
    {20, 0, 70, 0, 0, 0, 10, 0, 0, 0, 0, 0},
};

extern const MotionTable unscheduledMotions[] = {
    {unscheduledChoices, unscheduledWeightsA[0]},
    {unscheduledChoices, unscheduledWeightsB[0]},
};

extern const s32 interactionEventTypes[] = {10, 28, -1, -1};

struct MotionRoute {
    s32 count;
    const Vec* points;
};

extern "C" {
extern Vec lbl_802DEAA8[];
extern Vec lbl_802DEC28[];
extern Vec lbl_802DEDB4[];
extern Vec lbl_802DEFA0[];
}

extern const MotionRoute motionRoutes[] = {
    {0, NULL},
    {32, lbl_802DEAA8},
    {33, lbl_802DEC28},
    {41, lbl_802DEDB4},
    {38, lbl_802DEFA0},
};
