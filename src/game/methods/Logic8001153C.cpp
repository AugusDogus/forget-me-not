#include "dolphin/mtx.h"

struct RoomCell {
    s32 room;
    s32 area;
};

struct RoomNeighbors {
    s32 room;
    s32 adjacent[8];
};

extern "C" {
// Rooms 1 and 2 share the same 4 by 4 outdoor grid. Z varies fastest.
extern const s32 outdoorAreas[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

extern const RoomCell indoorAreas[42] = {
    { 3, 17}, { 4, 18}, { 5, 19}, { 6, 20}, { 7, 21}, { 8, 22}, { 9, 23},
    {10, 24}, {11, 25}, {12, 26}, {13, 27}, {14, 28}, {15, 29}, {16, 30},
    {17, 31}, {18, 32}, {19, 33}, {20, 34}, {21, 35}, {22, 36}, {23, 37},
    {24, 38}, {25, 39}, {26, 40}, {27, 41}, {28, 42}, {29, 43}, {30, 44},
    {31, 45}, {32, 46}, {33, 47}, {34, 48}, {35, 49}, {36, 50}, {37, 51},
    {38, 52}, {39, 53}, {40, 54}, {41, 55}, {42, 56}, {43, 57}, {44, 58},
};

// Start at +X and turn toward +Z in steps of 45 degrees. -1 is outside the grid.
extern const RoomNeighbors areaNeighbors[16] = {
    { 1, { 5,  6,  2, -1, -1, -1, -1, -1}},
    { 2, { 6,  7,  3, -1, -1, -1,  1,  5}},
    { 3, { 7,  8,  4, -1, -1, -1,  2,  6}},
    { 4, { 8, -1, -1, -1, -1, -1,  3,  7}},
    { 5, { 9, 10,  6,  2,  1, -1, -1, -1}},
    { 6, {10, 11,  7,  3,  2,  1,  5,  9}},
    { 7, {11, 12,  8,  4,  3,  2,  6, 10}},
    { 8, {12, -1, -1, -1,  4,  3,  7, 11}},
    { 9, {13, 14, 10,  6,  5, -1, -1, -1}},
    {10, {14, 15, 11,  7,  6,  5,  9, 13}},
    {11, {15, 16, 12,  8,  7,  6, 10, 14}},
    {12, {16, -1, -1, -1,  8,  7, 11, 15}},
    {13, {-1, -1, 14, 10,  9, -1, -1, -1}},
    {14, {-1, -1, 15, 11, 10,  9, 13, -1}},
    {15, {-1, -1, 16, 12, 11, 10, 14, -1}},
    {16, {-1, -1, -1, -1, 12, 11, 15, -1}},
};

s32 GetActorArea(s32 room, const Vec* position) {
    if (room == 1 || room == 2) {
        s32 x;
        s32 z;
        if (position->x < 54.0f) {
            x = 0;
        } else if (position->x < 99.0f) {
            x = 1;
        } else if (position->x < 152.97621f) {
            x = 2;
        } else {
            x = 3;
        }
        if (position->z < 64.0f) {
            z = 0;
        } else if (position->z < 130.0f) {
            z = 1;
        } else if (position->z < 194.0f) {
            z = 2;
        } else {
            z = 3;
        }
        return outdoorAreas[z + x * 4];
    }
    for (u32 i = 0; i < 42; ++i) {
        if (room == indoorAreas[i].room) {
            return indoorAreas[i].area;
        }
    }
    return 0;
}

s32 GetAdjacentActorArea(s32 room, s32 direction) {
    for (u32 i = 0; i < 16; ++i) {
        if (room == areaNeighbors[i].room) {
            return areaNeighbors[i].adjacent[direction];
        }
    }
    return -1;
}
}
