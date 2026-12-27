#include "game/ResidentLocations.h"

using namespace ResidentLocationData;

// The lists are writable in the original data section. Their directory
// exposes only the valid IDs, excluding zero padding at word boundaries.
// List variants depend on the chapter and the resident's spouse status.
// Resident 1, chapters 0 and 1
static s16 places01[76] = {
    39, 40, 41, 42, 43, 44, 45, 46, 47, 49, 50, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 63, 64, 65, 66, 68, 69, 70, 71, 72, 73, 74, 76,
    77, 81, 82, 83, 116, 123, 130, 131, 132, 134, 135, 136, 137, 138, 139, 141,
    142, 143, 144, 145, 146, 147, 148, 150, 151, 152, 153, 154, 155, 156, 157, 158,
    159, 161, 162, 163, 164, 166, 167, 168, 169, 170, 171,
};

// Resident 1, chapter 2 onward
static s16 places02[76] = {
    39, 40, 41, 42, 43, 44, 45, 46, 47, 49, 50, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 63, 64, 65, 66, 68, 69, 70, 71, 72, 73, 74, 76,
    77, 81, 82, 83, 116, 123, 130, 131, 132, 134, 135, 136, 137, 138, 139, 141,
    142, 143, 144, 145, 146, 147, 148, 150, 151, 152, 153, 154, 155, 156, 157, 158,
    159, 161, 162, 163, 164, 166, 167, 168, 169, 170, 171,
};

// Resident 2
static s16 places03[22] = {
    45, 46, 51, 52, 54, 55, 68, 76, 120, 121, 138, 146, 147, 148, 149, 150,
    157, 158, 159, 160, 163,
};

// Resident 2, spouse
static s16 places04[62] = {
    38, 39, 40, 41, 45, 46, 52, 56, 57, 58, 59, 60, 61, 62, 68, 77,
    87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102,
    103, 104, 105, 106, 107, 108, 109, 117, 118, 119, 120, 121, 130, 131, 133, 134,
    135, 136, 138, 141, 146, 147, 148, 149, 150, 157, 158, 159, 160, 163,
};

// Resident 3
static s16 places05[18] = {
    46, 47, 52, 53, 55, 74, 75, 76, 120, 121, 146, 149, 150, 158, 159, 160,
    161, 164,
};

// Resident 3, spouse
static s16 places06[62] = {
    38, 39, 40, 41, 46, 47, 52, 53, 55, 56, 57, 58, 59, 60, 61, 62,
    77, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101,
    102, 103, 104, 105, 106, 107, 108, 109, 117, 118, 119, 120, 121, 130, 131, 133,
    134, 135, 136, 138, 146, 147, 150, 158, 159, 160, 161, 163, 164,
};

// Resident 4
static s16 places07[44] = {
    42, 44, 45, 46, 47, 49, 51, 52, 53, 54, 55, 68, 70, 71, 72, 73,
    74, 76, 120, 121, 138, 139, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
    152, 153, 154, 156, 157, 158, 159, 160, 161, 163, 164,
};

// Resident 4, spouse
static s16 places08[82] = {
    38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 49, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 62, 68, 71, 77, 87, 88, 89, 90, 91, 92,
    93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108,
    109, 117, 118, 119, 120, 121, 130, 131, 133, 134, 135, 136, 138, 139, 141, 142,
    143, 144, 145, 146, 147, 148, 149, 150, 152, 153, 154, 156, 157, 158, 160, 161,
    163, 164,
};

// Resident 5
static s16 places09[26] = {
    45, 47, 83, 120, 121, 138, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
    153, 154, 157, 158, 159, 160, 161, 163, 164,
};

// Resident 6
static s16 places10[20] = {
    46, 47, 49, 50, 51, 52, 53, 55, 121, 141, 146, 152, 154, 155, 156, 157,
    160, 161, 162, 164,
};

// Resident 7
static s16 places11[34] = {
    41, 44, 47, 54, 56, 57, 58, 59, 77, 99, 100, 101, 102, 103, 104, 105,
    106, 107, 108, 109, 130, 131, 132, 134, 135, 136, 137, 138, 141, 147, 159, 163,
    164,
};

// Resident 8
static s16 places12[24] = {
    42, 44, 45, 46, 52, 54, 55, 66, 123, 137, 138, 146, 147, 148, 149, 150,
    152, 153, 158, 159, 160, 161, 163,
};

// Resident 9, chapters 0 and 1
static s16 places13[22] = {
    42, 45, 46, 51, 52, 65, 68, 74, 76, 137, 138, 146, 147, 148, 149, 150,
    157, 158, 159, 160, 161, 163,
};

// Resident 9, chapter 2 onward
static s16 places14[36] = {
    42, 43, 45, 46, 51, 52, 53, 54, 65, 66, 67, 68, 74, 76, 120, 121,
    137, 138, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 153, 157, 158, 159,
    160, 163, 164,
};

// Resident 10
static s16 places15[10] = {
    45, 65, 66, 67, 142, 143, 144, 145, 148, 149,
};

// Resident 11
static s16 places16[14] = {
    42, 44, 46, 55, 63, 141, 146, 147, 149, 150, 158, 160, 163,
};

// Resident 12
static s16 places17[34] = {
    42, 44, 46, 50, 51, 52, 53, 54, 55, 63, 137, 138, 142, 143, 144, 145,
    146, 147, 148, 149, 150, 152, 153, 154, 155, 156, 157, 158, 160, 161, 163, 164,
    166,
};

// Resident 13, chapters 0 and 1
static s16 places18[16] = {
    42, 44, 45, 46, 52, 63, 68, 121, 138, 146, 147, 148, 149, 150, 160, 163,
};

// Resident 13, chapter 2
static s16 places19[24] = {
    42, 45, 46, 51, 52, 53, 63, 68, 120, 138, 141, 146, 147, 148, 149, 150,
    153, 154, 157, 158, 160, 163, 164,
};

// Resident 13, chapter 3 onward
static s16 places20[26] = {
    42, 44, 45, 46, 47, 51, 52, 53, 54, 63, 120, 121, 137, 138, 141, 146,
    147, 148, 149, 150, 154, 157, 160, 163, 164,
};

// Resident 14
static s16 places21[10] = {
    42, 43, 44, 47, 64, 86, 120, 139, 146, 160,
};

// Resident 15
static s16 places22[24] = {
    42, 43, 44, 45, 46, 52, 54, 55, 64, 65, 137, 138, 146, 147, 148, 149,
    150, 152, 158, 159, 160, 161, 166,
};

// Resident 16, chapters 0 through 2
static s16 places23[34] = {
    42, 43, 45, 46, 51, 52, 53, 55, 64, 68, 121, 138, 141, 142, 143, 144,
    145, 146, 147, 148, 149, 150, 152, 153, 154, 156, 157, 158, 160, 161, 163, 164,
    166,
};

// Resident 16, chapter 3 onward
static s16 places24[42] = {
    42, 43, 44, 45, 46, 49, 50, 51, 52, 53, 54, 55, 64, 65, 66, 68,
    120, 137, 138, 139, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 152, 153,
    154, 156, 157, 158, 159, 160, 161, 163, 164, 166,
};

// Resident 17, chapter 0
static s16 places25[20] = {
    42, 44, 46, 52, 55, 85, 138, 141, 146, 147, 148, 149, 150, 152, 153, 158,
    159, 160, 161, 163,
};

// Resident 17, chapter 1 onward
static s16 places26[26] = {
    44, 46, 47, 52, 53, 54, 55, 74, 85, 121, 137, 138, 142, 143, 144, 145,
    146, 147, 150, 157, 158, 160, 161, 163, 164,
};

// Resident 18
static s16 places27[20] = {
    42, 44, 46, 52, 55, 138, 141, 146, 147, 148, 149, 150, 152, 153, 158, 159,
    160, 161, 163, 166,
};

// Resident 19
static s16 places28[22] = {
    50, 53, 120, 131, 138, 139, 141, 146, 147, 150, 156, 158, 159, 160, 163, 164,
    167, 168, 169, 170, 171,
};

// Resident 20
static s16 places29[34] = {
    45, 46, 47, 49, 51, 52, 53, 54, 55, 74, 126, 137, 138, 139, 141, 142,
    143, 144, 145, 146, 147, 148, 149, 150, 153, 154, 155, 157, 158, 159, 160, 161,
    163, 164,
};

// Resident 21
static s16 places30[24] = {
    49, 138, 139, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 153, 154,
    155, 157, 158, 159, 160, 161, 163, 164,
};

// Resident 22
static s16 places31[28] = {
    45, 47, 48, 52, 54, 55, 65, 121, 137, 138, 139, 141, 142, 143, 144, 145,
    146, 147, 148, 149, 152, 153, 155, 157, 158, 159, 161, 163,
};

// Resident 23
static s16 places32[32] = {
    42, 44, 45, 46, 47, 48, 51, 52, 53, 55, 65, 66, 120, 138, 141, 142,
    143, 144, 145, 146, 147, 148, 149, 150, 153, 154, 157, 158, 159, 160, 163, 164,
};

// Resident 24
static s16 places33[24] = {
    51, 52, 55, 70, 71, 138, 142, 143, 144, 145, 146, 147, 148, 149, 150, 152,
    157, 158, 159, 160, 161, 163, 164,
};

// Resident 25
static s16 places34[22] = {
    52, 54, 55, 70, 71, 137, 138, 142, 143, 144, 145, 146, 147, 148, 149, 150,
    152, 158, 159, 160, 161, 163,
};

// Resident 26
static s16 places35[44] = {
    42, 44, 45, 46, 47, 49, 50, 51, 52, 53, 54, 55, 65, 66, 68, 70,
    71, 72, 73, 74, 76, 84, 138, 139, 141, 142, 143, 144, 145, 146, 147, 148,
    149, 150, 152, 153, 154, 156, 157, 158, 160, 161, 163, 164,
};

// Resident 27
static s16 places36[18] = {
    46, 51, 53, 74, 75, 141, 142, 143, 144, 145, 146, 150, 157, 159, 160, 161,
    164,
};

// Resident 28
static s16 places37[16] = {
    46, 52, 53, 55, 76, 138, 146, 147, 150, 158, 159, 160, 161, 162, 163, 164,
};

// Resident 29
static s16 places38[18] = {
    42, 45, 46, 52, 54, 55, 137, 138, 146, 147, 148, 149, 150, 158, 159, 160,
    161, 163,
};

// Resident 30
static s16 places39[10] = {
    46, 47, 52, 53, 55, 146, 147, 158, 160, 164,
};

// Resident 31, chapter 0
static s16 places40[14] = {
    44, 45, 46, 47, 52, 65, 66, 146, 148, 149, 158, 159, 160,
};

// Resident 31, chapter 1 onward
static s16 places41[20] = {
    42, 44, 45, 46, 47, 52, 54, 65, 66, 121, 137, 146, 148, 149, 152, 158,
    159, 160, 166,
};

// Resident 35
static s16 places42[4] = {
    138, 147, 150, 163,
};

// Resident 36
static s16 places43[10] = {
    44, 47, 65, 137, 148, 149, 152,
};

const List residentLocationLists[44] = {
    {0, NULL},
    {75, places01},
    {75, places02},
    {21, places03},
    {62, places04},
    {18, places05},
    {61, places06},
    {43, places07},
    {82, places08},
    {25, places09},
    {20, places10},
    {33, places11},
    {23, places12},
    {22, places13},
    {35, places14},
    {10, places15},
    {13, places16},
    {33, places17},
    {16, places18},
    {23, places19},
    {25, places20},
    {10, places21},
    {23, places22},
    {33, places23},
    {42, places24},
    {20, places25},
    {25, places26},
    {20, places27},
    {21, places28},
    {34, places29},
    {24, places30},
    {28, places31},
    {32, places32},
    {23, places33},
    {22, places34},
    {44, places35},
    {17, places36},
    {16, places37},
    {18, places38},
    {10, places39},
    {13, places40},
    {19, places41},
    {4, places42},
    {7, places43},
};

// The category is read independently of the type. Candidate collection
// admits categories 1 and 3, then tests whether the type is Indoor.
// Bits 115 through 121 in otherFlags affect resident 1's actions and stats.
const Record residentLocations[194] = {
    // 0
    {{Either}, {}, Other, 0},
    {{Either}, {}, Other, 0},
    {{Either | 0x04}, {}, ResidentTarget, 0},
    {{Either | 0x08}, {}, ResidentTarget, 0},
    {{Either | 0x10}, {}, ResidentTarget, 0},
    {{Either | 0x20}, {}, ResidentTarget, 0},
    {{Either | 0x40}, {}, ResidentTarget, 0},
    {{Either | 0x80}, {}, ResidentTarget, 0},
    {{Either, 0x01}, {}, ResidentTarget, 0},
    {{Either, 0x02}, {}, ResidentTarget, 0},
    // 10
    {{Either, 0x04}, {}, ResidentTarget, 0},
    {{Either, 0x08}, {}, ResidentTarget, 0},
    {{Either, 0x10}, {}, ResidentTarget, 0},
    {{Either, 0x20}, {}, ResidentTarget, 0},
    {{Either, 0x40}, {}, ResidentTarget, 0},
    {{Either, 0x80}, {}, ResidentTarget, 0},
    {{Either, 0, 0x01}, {}, ResidentTarget, 0},
    {{Either, 0, 0x02}, {}, ResidentTarget, 0},
    {{Either, 0, 0x04}, {}, ResidentTarget, 0},
    {{Either, 0, 0x08}, {}, ResidentTarget, 0},
    // 20
    {{Either, 0, 0x10}, {}, ResidentTarget, 0},
    {{Either, 0, 0x20}, {}, ResidentTarget, 0},
    {{Either, 0, 0x40}, {}, ResidentTarget, 0},
    {{Either, 0, 0x80}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x01}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x02}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x04}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x08}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x10}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x20}, {}, ResidentTarget, 0},
    // 30
    {{Either, 0, 0, 0x40}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0x80}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0, 0x01}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0, 0x02}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0, 0x04}, {}, ResidentTarget, 0},
    {{Either, 0, 0, 0, 0x08}, {}, ResidentTarget, 0},
    {{}, {}, Other, 0},
    {{Inside, 0, 0, 0, 0, 0, 0, 0x04}, {}, Other, 1},
    {{Inside | 0x04}, {0xA8}, Other, 3},
    {{Inside, 0x02}, {0xAB, 0x04}, Indoor, 3},
    // 40
    {{Inside, 0, 0, 0, 0, 0xC0, 0x03}, {0xAB, 0x04, 0, 0, 0, 0x10}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0x30}, {0xAB, 0x04, 0, 0, 0, 0x10}, Indoor, 3},
    {{Inside, 0xE0}, {0xC3, 0xB8, 0xFF, 0x85, 0x24, 0x01}, Indoor, 3},
    {{Inside, 0, 0x07}, {0x83, 0x20, 0xF0}, Indoor, 3},
    {{Inside, 0, 0, 0, 0x02, 0, 0, 0, 0x18}, {0xC3, 0x8C, 0xBB, 0x87, 0x84, 0x05}, Indoor, 3},
    {{Inside, 0x0C}, {0xCF, 0x79, 0xEE, 0xD0, 0xA4, 0x85, 0x01}, Indoor, 3},
    {{Inside, 0, 0, 0x1C, 0, 0, 0, 0, 0x80}, {0xFF, 0xBE, 0xEF, 0x97, 0xFC, 0x05}, Indoor, 3},
    {{Inside, 0, 0, 0x20, 0, 0, 0, 0, 0x40}, {0xF3, 0x07, 0x18, 0xD2, 0xC4, 0x85}, Indoor, 3},
    {{Inside}, {0x03, 0, 0, 0xC0, 0, 0x08, 0x01}, Indoor, 3},
    {{Inside, 0, 0x80}, {0xC3, 0x02, 0x80, 0x30, 0x04, 0, 0x01}, Indoor, 3},
    // 50
    {{Inside, 0, 0x20}, {0x03, 0x02, 0x81, 0x08, 0x04, 0x08, 0x02}, Indoor, 3},
    {{Inside, 0, 0x40}, {0xC7, 0x32, 0xCD, 0x90, 0x0D, 0x80}, Indoor, 3},
    {{Inside, 0, 0, 0x80, 0x01, 0, 0, 0, 0x20}, {0xFF, 0x3E, 0xEF, 0xD7, 0xF7, 0x05}, Indoor, 3},
    {{Inside, 0x01, 0, 0x40}, {0xF3, 0x22, 0xCD, 0x9A, 0x5C, 0x0C, 0x02}, Indoor, 3},
    {{Inside, 0, 0x08}, {0xC7, 0x2C, 0xA9, 0x52, 0x26, 0x05}, Indoor, 3},
    {{Inside, 0, 0, 0x80, 0x01, 0, 0, 0, 0x20}, {0xF7, 0x8E, 0xE1, 0xD7, 0x77, 0x20}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0x80}, {0xAB, 0x04, 0, 0, 0, 0x18}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x02}, {0xAB, 0x04, 0, 0, 0, 0x30}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x04}, {0xAB, 0x04, 0, 0, 0, 0x30}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x04}, {0xAB, 0x04}, Indoor, 3},
    // 60
    {{Inside | 0x04}, {0xA8}, Other, 3},
    {{Inside | 0x08}, {0xA8}, Other, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x01}, {0xA8}, Other, 3},
    {{Inside, 0xE0}, {0x03, 0x80, 0x0F, 0, 0, 0x40}, Indoor, 3},
    {{Inside, 0, 0x07}, {0x03, 0, 0xF0, 0, 0, 0x40}, Indoor, 3},
    {{Inside, 0x04}, {0x03, 0x70, 0xA0, 0xC0, 0x84, 0x05}, Indoor, 3},
    {{Inside, 0x10}, {0x03, 0x68, 0x80, 0x80, 0x84, 0x01}, Indoor, 3},
    {{Inside}, {0, 0x60}, Indoor, 3},
    {{Inside, 0x08}, {0xCF, 0x30, 0xC6, 0, 0x04, 0, 0x01}, Indoor, 3},
    {{Inside}, {0x03}, Indoor, 3},
    // 70
    {{Inside}, {0x43, 0, 0, 0, 0x07}, Indoor, 3},
    {{Inside, 0, 0, 0x0C}, {0xC3, 0, 0, 0, 0x07}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x80}, {0x43, 0, 0, 0, 0x04}, Indoor, 3},
    {{Inside, 0, 0, 0x10}, {0x43, 0, 0, 0, 0x04}, Indoor, 3},
    {{Inside, 0, 0, 0x20, 0, 0, 0, 0, 0x40}, {0x53, 0x30, 0, 0x12, 0x0C}, Indoor, 3},
    {{Inside}, {0x10, 0, 0, 0, 0x08}, Indoor, 3},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x20}, {0x57, 0x30, 0, 0, 0x14, 0x08}, Indoor, 3},
    {{Outside, 0, 0, 0, 0, 0x80}, {0xAB, 0x04}, Outdoor, 1},
    {{Outside}, {}, Other, 1},
    {{Outside}, {}, Other, 1},
    // 80
    {{Outside}, {}, Other, 1},
    {{Outside}, {0x03}, Other, 1},
    {{Outside}, {0x03}, Other, 1},
    {{Outside | 0x80}, {0x03, 0x01}, Outdoor, 1},
    {{Outside, 0, 0, 0, 0x80}, {0, 0, 0, 0, 0x04}, Outdoor, 1},
    {{Outside, 0, 0, 0, 0, 0x02}, {0, 0, 0, 0x03}, Outdoor, 1},
    {{Outside, 0, 0, 0, 0, 0x02}, {0, 0, 0x10}, Outdoor, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside, 0, 0, 0, 0, 0, 0, 0x80}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    // 90
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x01}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    // 100
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 3},
    {{Inside}, {0xA8, 0x04}, Other, 1},
    {{Inside}, {0xA8, 0x04}, Other, 3},
    // 110
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {}, Indoor, 1},
    {{Inside}, {0x03}, Other, 1},
    {{Inside, 0, 0, 0, 0, 0, 0, 0, 0x01}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    {{Inside}, {0xA8}, Other, 1},
    // 120
    {{Outside, 0, 0, 0, 0, 0x02}, {0xFC, 0x3D, 0xBD, 0xBD, 0x0F, 0x05}, Outdoor, 1},
    {{Outside, 0, 0, 0, 0, 0x02}, {0xFC, 0xB7, 0xEB, 0x77, 0xFF, 0x01}, Outdoor, 1},
    {{Outside}, {}, Outdoor, 1},
    {{Inside}, {0x03, 0x08}, Other, 1},
    {{Inside}, {}, Other, 1},
    {{Inside}, {}, Other, 1},
    {{Outside, 0, 0x40}, {0, 0, 0, 0x10}, Other, 1},
    {{Inside}, {}, Other, 1},
    {{Inside}, {}, Other, 1},
    {{Outside}, {}, Other, 1},
    // 130
    {{Outside, 0, 0, 0, 0, 0xC0, 0x03}, {0xAB, 0x04, 0, 0, 0, 0x10}, Outdoor, 3},
    {{Outside}, {0xAB, 0x04, 0, 0x08}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0x20}, {0x03, 0x04}, Outdoor, 3},
    {{Outside}, {0xA8}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x10}, {0xAB, 0x04, 0, 0, 0, 0x20}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x10}, {0xAB, 0x04, 0, 0, 0, 0x20}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x10}, {0xAB, 0x04, 0, 0, 0, 0x20}, Outdoor, 3},
    {{Outside, 0, 0x10}, {0x03, 0x3C, 0xA9, 0x52, 0x22, 0x05}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0x20}, {0xEF, 0x3D, 0xEF, 0xFF, 0x37, 0x02}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0x40}, {0xC3, 0, 0x90, 0x78, 0x04}, Outdoor, 3},
    // 140
    {{Outside}, {}, Other, 3},
    {{Outside, 0, 0, 0, 0x80}, {0xCB, 0xA7, 0xCC, 0xFD, 0x0C}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x01}, {0xC3, 0x61, 0xC1, 0xF2, 0x0F}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x01}, {0xC3, 0x61, 0xC1, 0xF2, 0x0F}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x01}, {0xC3, 0x61, 0xC1, 0xF2, 0x0F}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x01}, {0xC3, 0x61, 0xC1, 0xF2, 0x0F}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x02}, {0xFF, 0xBF, 0xFF, 0xFF, 0xFF, 0x05}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x04}, {0xEF, 0xBD, 0xEF, 0xFF, 0x77, 0x02}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x08}, {0xCF, 0x79, 0xEF, 0xF5, 0xA7, 0x05}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x08}, {0xDC, 0xF9, 0xEF, 0xF5, 0xA7, 0x05}, Outdoor, 3},
    // 150
    {{Outside, 0, 0, 0, 0, 0x01}, {0xFF, 0xBD, 0xEF, 0xBF, 0x3F, 0x02}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0, 0, 0x08}, {0x03, 0, 0, 0x20}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0, 0, 0x40}, {0xC3, 0x0A, 0xE1, 0x45, 0x07, 0x05}, Outdoor, 3},
    {{Outside, 0, 0, 0x03}, {0xC3, 0x29, 0xC5, 0xF5, 0x04}, Outdoor, 3},
    {{Outside, 0, 0x80}, {0xC3, 0x03, 0xCD, 0xB0, 0x04}, Outdoor, 3},
    {{Outside}, {0x03, 0x02, 0x01, 0x70, 0, 0, 0x01}, Outdoor, 3},
    {{Outside, 0, 0x20}, {0xC3, 0x02, 0xC1, 0x08, 0x04, 0, 0x02}, Outdoor, 3},
    {{Outside, 0, 0x40}, {0xCF, 0x33, 0xCD, 0xF2, 0x0D}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x10}, {0xFF, 0xBD, 0xE5, 0xFF, 0xF7, 0x21}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x10}, {0x7F, 0x3D, 0xA0, 0xFD, 0xBB, 0x21}, Outdoor, 3},
    // 160
    {{Outside, 0, 0, 0, 0, 0x02}, {0xFC, 0xBF, 0xFF, 0xBF, 0xFF, 0x05}, Outdoor, 3},
    {{Outside, 0, 0, 0x1C, 0, 0, 0, 0, 0x80}, {0xF3, 0x1B, 0xE1, 0x77, 0x3F}, Outdoor, 3},
    {{Inside, 0x01, 0, 0x40}, {0x03, 0x02, 0, 0, 0x10, 0x08, 0x02}, Indoor, 3},
    {{Outside, 0, 0, 0, 0, 0x20}, {0xEF, 0xBD, 0xCF, 0xFF, 0x37, 0x02}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0x20}, {0xF3, 0x27, 0xCD, 0xBA, 0x5D, 0x04, 0x02}, Outdoor, 3},
    {{Outside}, {}, Outdoor, 3},
    {{Outside, 0, 0, 0, 0, 0, 0, 0x20}, {0x03, 0, 0xE1, 0x04, 0, 0x01}, Outdoor, 3},
    {{Outside}, {0x03, 0, 0, 0x08}, Other, 0},
    {{Outside}, {0x03, 0, 0, 0x08}, Other, 0},
    {{Outside}, {0x03, 0, 0, 0x08}, Other, 0},
    // 170
    {{Outside}, {0x03, 0, 0, 0x08}, Other, 0},
    {{Outside}, {0x03, 0, 0, 0x08}, Other, 0},
    {{Either, 0, 0, 0, 0, 0x80}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0x80}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0x80}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x01}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x02}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0x40}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x10}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x10}, {}, AnimalTarget, 0},
    // 180
    {{Either, 0, 0, 0, 0, 0, 0x20}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x20}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x04}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x08}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x08}, {}, AnimalTarget, 0},
    {{Either, 0, 0, 0, 0, 0, 0x08}, {}, AnimalTarget, 0},
    {{Outside, 0, 0, 0, 0, 0, 0x40}, {}, AnimalTarget, 0},
    {{Outside, 0, 0, 0, 0, 0, 0x80}, {}, AnimalTarget, 0},
    {{Outside, 0, 0, 0, 0, 0, 0, 0x01}, {}, AnimalTarget, 0},
    {{Outside, 0, 0, 0, 0, 0, 0, 0x02}, {}, AnimalTarget, 0},
    // 190
    {{Outside}, {}, Other, 0},
    {{Either}, {}, Other, 0},
    {{Either}, {}, Other, 0},
    {{Either}, {}, Other, 0},
};

// Rows 1 through 33 are the base slots. Chapter and spouse variants
// follow. The day mask uses GameTime::Day(), which ranges from 0 to 9.
const Traits residentTraits[47] = {
    // Unmapped resident
    { 0,  0, { 0,  0,   0}, 0x000},
    // Base slots
    { 6, 50, {50, 50,  50}, 0x044},
    { 6, 70, {75, 80,  70}, 0x044},
    {10, 65, {25, 85,  45}, 0x084},
    { 9, 55, {70, 25,  30}, 0x044},
    {10, 50, {40, 20,  40}, 0x044},
    { 5, 60, {50, 70,  80}, 0x010},
    { 5, 50, {70, 25, 100}, 0x044},
    { 7, 60, {50, 75,  70}, 0x044},
    { 7, 50, {45, 20,  60}, 0x044},
    { 6, 70, {80, 35,  90}, 0x044},
    { 6, 50, {50, 40,  90}, 0x210},
    { 6, 50, {60, 55,  70}, 0x210},
    { 6, 55, {30, 60,  70}, 0x210},
    { 5, 75, {60, 35,  85}, 0x210},
    { 5, 50, {55, 60,  70}, 0x210},
    { 6, 70, {40, 65,  70}, 0x210},
    { 6, 50, {75, 40,  65}, 0x044},
    { 6, 70, {60, 65,  70}, 0x044},
    {13, 50, {25, 40,  40}, 0x010},
    {10, 60, {60, 60,  40}, 0x044},
    { 9, 50, {70, 10,  40}, 0x001},
    { 6, 65, {65, 50,  70}, 0x044},
    { 6, 50, {30, 45,  70}, 0x044},
    { 8, 75, {80, 55,  75}, 0x210},
    { 8, 50, {40, 70,  70}, 0x210},
    {12, 85, {30, 70,  60}, 0x044},
    {10, 70, {40, 40,  80}, 0x042},
    { 7, 50, {60, 20,  50}, 0x010},
    { 6, 60, {60, 55,  85}, 0x210},
    { 6, 50, {35, 30,  65}, 0x210},
    { 7, 60, {90, 35,  75}, 0x010},
    { 5, 60, {60, 85,  50}, 0x044},
    { 8, 55, {60, 35,  80}, 0x37B},
    // Chapter variants for residents 9, 13 and 16
    { 7, 50, {65, 30,  70}, 0x044},
    { 6, 55, {35, 55,  65}, 0x210},
    { 6, 50, {45, 35,  60}, 0x210},
    { 6, 50, {60, 45,  80}, 0x210},
    { 6, 60, {55, 75,  60}, 0x044},
    // Spouse variants for residents 2, 3 and 4
    { 6, 70, {75, 80, 100}, 0x044},
    { 8, 65, {40, 85, 100}, 0x044},
    { 7, 55, {70, 25, 100}, 0x044},
    // Resident 1 in chapter 1 with spouse 3 or 4, then chapters 2, 3 and the default
    { 8, 50, {50, 50,  50}, 0x044},
    { 7, 50, {50, 50,  50}, 0x044},
    { 7, 50, {50, 50,  50}, 0x044},
    { 7, 30, {50, 50,  50}, 0x044},
    { 7, 50, {50, 50,  50}, 0x044},
};
