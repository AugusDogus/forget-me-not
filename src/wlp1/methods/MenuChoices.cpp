#include "dolphin/types.h"
#include "game/ToolRack.h"

struct CookingCategory {
    u32 requiredLevel;
    s32 category;
    u32 message;
};

struct NameKey {
    u16 code;
    bool disabled;
};

struct NameSubject {
    u32 id;
    u16 kind;
    s32 model;
};

struct OrderPage {
    u8 next[8];
    s32 message;
};

struct IconPosition {
    f32 x, y;
};

extern "C" {
CookingCategory cookingCategories[] = {
    {1, 0, 74}, {2, 1, 75}, {3, 2, 76}, {1, 3, 77}, {2, 4, 78},
};

// The name editor navigates six rows of fifteen keys. A set high bit
// tells it to append a two-byte character. The last two keys are disabled.
#define KEY(glyph) {0x8000 | (glyph), false}

NameKey nameKeys[] = {
    KEY(11), KEY(12), KEY(13), KEY(14), KEY(15),
    KEY(16), KEY(17), KEY(18), KEY(19), KEY(20),
    KEY(21), KEY(22), KEY(23), KEY(24), KEY(25),

    KEY(26), KEY(27), KEY(28), KEY(29), KEY(30),
    KEY(31), KEY(32), KEY(33), KEY(34), KEY(35),
    KEY(36), KEY(216), KEY(217), KEY(218), KEY(219),

    KEY(220), KEY(221), KEY(222), KEY(223), KEY(224),
    KEY(225), KEY(226), KEY(227), KEY(228), KEY(229),
    KEY(230), KEY(231), KEY(232), KEY(233), KEY(234),

    KEY(235), KEY(236), KEY(237), KEY(238), KEY(239),
    KEY(240), KEY(241), KEY(0), KEY(1), KEY(2),
    KEY(3), KEY(4), KEY(5), KEY(6), KEY(7),

    KEY(8), KEY(9), KEY(205), KEY(206), KEY(202),
    KEY(203), KEY(213), KEY(212), KEY(209), KEY(207),
    KEY(214), KEY(210), KEY(211), KEY(200), KEY(215),

    KEY(10), KEY(201), KEY(242), KEY(198), KEY(199),
    KEY(243), KEY(244), KEY(245), KEY(246), KEY(247),
    KEY(248), KEY(249), KEY(250), {2, true}, {2, true},
};

#undef KEY

// The editor chooses a preview model by subject. Kinds 4 and 5 read
// the model from the save data. Kinds 0 and 7 have no preview.
NameSubject nameSubjects[] = {
    {0, 1, 0}, {1, 1, 0}, {2, 1, 1}, {3, 7, 0},
    {4, 6, 139}, {5, 6, 142}, {6, 6, 145}, {7, 6, 148},
    {8, 6, 151}, {9, 6, 154}, {10, 6, 157}, {11, 6, 160},
    {12, 6, 163}, {13, 6, 166}, {14, 6, 169}, {15, 6, 172},
    {16, 6, 175}, {17, 6, 178}, {18, 6, 181}, {19, 6, 184},
    {20, 6, 187}, {21, 6, 190}, {22, 6, 193}, {23, 6, 196},
    {24, 6, 199}, {25, 6, 202}, {26, 6, 205}, {27, 6, 208},
    {28, 6, 256}, {29, 6, 259}, {30, 6, 262}, {31, 6, 265},
    {32, 6, 268}, {33, 6, 271}, {34, 6, 274}, {35, 6, 277},
    {36, 6, 280},
    {37, 2, 49}, {38, 2, 50}, {39, 2, 51}, {40, 2, 52},
    {41, 2, 53}, {42, 2, 54}, {43, 2, 55}, {44, 2, 56},
    {45, 3, 57}, {46, 3, 58}, {47, 3, 59}, {48, 3, 60},
    {49, 3, 61}, {50, 3, 62}, {51, 3, 63}, {52, 3, 64},
    {53, 4, 0}, {54, 5, 0}, {55, 0, 0}, {56, 0, 0}, {57, 0, 0},
};

IconPosition orderIconPositions[5] = {};
extern const s32 orderAnimalIds[] = {2, 3, 14, 15, 20, 21, 8, 9};

// Each choice leads to another order step. The final six steps have
// no further choices, so their page records are zero-initialized.
enum { Finish = 23, Unused = 25 };
OrderPage orderPages[24] = {
    {{1, 2, 3, 4, Unused, Unused, Unused, Unused}, 31},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 19},
    {{Finish, Unused, Unused, Unused, Unused, Unused, Unused, Unused}, 20},
    {{Finish, Finish, Unused, Unused, Unused, Unused, Unused, Unused}, 21},
    {{6, 5, Unused, Unused, Unused, Unused, Unused, Unused}, 34},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 22},
    {{7, 7, 7, 7, 7, 7, 7, 7}, 22},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 35},
    {{9, 10, Unused, Unused, Unused, Unused, Unused, Unused}, 32},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 23},
    {{17, 17, 17, Unused, Unused, Unused, Unused, Unused}, 24},
    {{Finish, Finish, Finish, Finish, Finish, Unused, Unused, Unused}, 26},
    {{Finish, Finish, Finish, Finish, Unused, Unused, Unused, Unused}, 33},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 27},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 29},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 28},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 30},
    {{Finish, Finish, Finish, Finish, Finish, Finish, Finish, Finish}, 25},
};

s32 toolShelfWidths[ToolRack::Count] = {
    104, 104, 48, 72, 80, 80, 80, 64, 64, 64, 80,
    88, 32, 32, 64, 104, 120, 104, 72, 72, 80, 80,
};
}
