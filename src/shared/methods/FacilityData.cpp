#include "game/FacilityFlags.h"

struct MenuPosition {
    f32 x, y;
};

struct FacilityResource {
    u16 group;
    u16 id;
};

extern "C" {
#ifdef AWL_HOST
extern const f32 lbl_1_rodata_1E80 = 0.0f;
extern const f32 lbl_1_rodata_1EB8 = 3.0f;
extern const f32 lbl_1_rodata_1EFC = -2.0f;
extern const char lbl_1_data_7A28[] = "ObjectFacility.cpp";
#endif
extern const s32 facilityItems[4] = {0x459, 0x466, 0x468, 0x45A};
extern const u8 supplySlotOrder[3] = {2, 1, 0};

extern const FacilityConfig facilityConfigs[] = {
    {1,  0, 149}, {2,  0,  33}, {2,  0,  36}, {2,  0,  37},
    {4,  0,  10}, {2,  0,  25}, {2,  0,  26}, {2,  0,  27},
    {2,  0,  20}, {2,  0,  19}, {2,  0,  21}, {2,  0,  22},
    {3,  0, 153}, {3,  0, 155}, {1, 24, 162}, {4, 35,   1},
    {0, 57,   0}, {4, 58,   3}, {0,  0,   0}, {4, 65,   2},
    {4, 65,   2}, {4, 65,   2}, {4, 45,   2}, {4,  0,   2},
    {4, 49,   3}, {4, 53,   2}, {0,  0,   0}, {0,  0,   0},
    {4,  0,  11}, {4,  0,  10}, {4,  0,   0},
};

extern const f32 facilityStep = 2.0f;
extern const u8 supplySeparator[] = {0x80, 0xC7, 0, 0};
extern const u8 supplyQuantityFormat[] = {0x2A, 0, 2, 0};
extern const MenuPosition supplyMenuPosition = {0.0f, 50.0f};
extern const s32 noFacilitySelection = -1;

extern const FacilityResource facilityResources[] = {
    {0, 472}, {1, 473}, {2, 474}, {3, 475},
    {4, 480}, {4, 481}, {4, 482}, {3, 476},
    {4, 483}, {4, 484}, {3, 477}, {4, 485},
    {4, 486}, {4, 487}, {2, 478}, {3, 488},
    {3, 489}, {3, 490}, {2, 479}, {3, 491},
    {3, 492}, {3, 493}, {1, 153},
};

extern const MenuPosition facilityMenuPosition = {0.0f, 50.0f};
s32 facilityDecrease = 1;
s32 facilityIncrease = 1;
}
