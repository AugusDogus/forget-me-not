#include "game/Motion.h"

extern "C" {
extern const MotionStep* banMotionSequences[24];
extern const MotionStep* besuMotionSequences[11];
extern const MotionStep* darilMotionSequences[10];
extern const MotionStep* floraMotionSequences[11];
extern const MotionStep* gafaMotionSequences0[9];
extern const MotionStep* gariMotionSequences[33];
extern const MotionStep* godiMotionSequences[12];
extern const MotionStep* guraMotionSequences[17];
extern const MotionStep* gusuMotionSequences0[8];
extern const MotionStep* hyuMotionSequences0[13];
extern const MotionStep* hyuMotionSequences1[13];
extern const MotionStep* hyuMotionSequences2[13];
extern const MotionStep* hyuMotionSequences3[12];
extern const MotionStep* kartMotionSequences[11];
extern const MotionStep* keitMotionSequences0[11];
extern const MotionStep* keitMotionSequences1[13];
extern const MotionStep* keseMotionSequences[25];
extern const MotionStep* koro1MotionSequences[16];
extern const MotionStep* koro2MotionSequences[16];
extern const MotionStep* koro3MotionSequences[16];
extern const MotionStep* kuriMotionSequences[10];
extern const MotionStep* mashMotionSequences[11];
extern const MotionStep* mkmkMotionSequences[10];
extern const MotionStep* moiMotionSequences0[7];
extern const MotionStep* mumuMotionSequences0[15];
extern const MotionStep* namiMotionSequences0[13];
extern const MotionStep* ninaMotionSequences[10];
extern const MotionStep* padoMotionSequences0[8];
extern const MotionStep* pasaMotionSequences[24];
extern const MotionStep* rockMotionSequences[13];
extern const MotionStep* romaMotionSequences0[11];
extern const MotionStep* ruMotionSequences[9];
extern const MotionStep* rumiMotionSequences0[17];
extern const MotionStep* rumiMotionSequences1[13];
extern const MotionStep* sanMotionSequences[9];
extern const MotionStep* sebaMotionSequences[12];
extern const MotionStep* sepiMotionSequences0[15];
extern const MotionStep* childMotionSequences0[104];
extern const MotionStep* childMotionSequences1[92];
extern const MotionStep* childMotionSequences2[94];
extern const MotionStep* suaMotionSequences[12];
extern const MotionStep* takaMotionSequences[11];
extern const MotionStep* teiMotionSequences[9];
extern const MotionStep* romaMotionSequences1[3];
extern const MotionStep* rumiMotionSequences2[3];
extern const MotionStep* gusuMotionSequences1[7];
extern const MotionStep* gusuMotionSequences2[4];
extern const MotionStep* moiMotionSequences1[7];
extern const MotionStep* gafaMotionSequences1[4];
extern const MotionStep* padoMotionSequences1[7];
extern const MotionStep* mumuMotionSequences1[1];
extern const MotionStep* namiMotionSequences1[1];
extern const MotionStep* sepiMotionSequences1[1];
extern const MotionStep* childMotionSequences3[1];
extern const MotionStep* childMotionSequences4[1];
extern const MotionStep* childMotionSequences5[1];

// The chapter mask controls eager loading. The last record has no slot.
const MotionFiles motionBankFiles[74] = {
    {"boy_0.anm.arc", "boy_0_subact.arc", "boy_0_subanm.arc", playerMotionSequences, 0x3F},
    {"son_0.anm.arc", "son_0_subact.arc", "son_0_subanm.arc", childMotionSequences0, 0x03},
    {"son_1.anm.arc", "son_1_subact.arc", "son_1_subanm.arc", childMotionSequences1, 0x04},
    {"son_2.anm.arc", "son_2_subact.arc", "son_2_subanm.arc", childMotionSequences2, 0x38},
    {"son_3.anm.arc", "son_3_subact.arc", "son_3_subanm.arc", childMotionSequences3, 0x00},
    {"son_4.anm.arc", "son_4_subact.arc", "son_4_subanm.arc", childMotionSequences4, 0x00},
    {"son_5.anm.arc", "son_5_subact.arc", "son_5_subanm.arc", childMotionSequences5, 0x00},
    {"taka_0.anm.arc", "taka_0_subact.arc", "taka_0_subanm.arc", takaMotionSequences, 0x3F},
    {"roma_0.anm.arc", "roma_0_subact.arc", "roma_0_subanm.arc", romaMotionSequences0, 0x3F},
    {"roma_1.anm.arc", "roma_1_subact.arc", "roma_1_subanm.arc", romaMotionSequences1, 0x00},
    {"rumi_0.anm.arc", "rumi_0_subact.arc", "rumi_0_subanm.arc", rumiMotionSequences0, 0x07},
    {"rumi_1.anm.arc", "rumi_1_subact.arc", "rumi_1_subanm.arc", rumiMotionSequences1, 0x3C},
    {"rumi_2.anm.arc", "rumi_2_subact.arc", "rumi_2_subanm.arc", rumiMotionSequences2, 0x00},
    {"seba_0.anm.arc", "seba_0_subact.arc", "seba_0_subanm.arc", sebaMotionSequences, 0x3F},
    {"sua_0.anm.arc", "sua_0_subact.arc", "sua_0_subanm.arc", suaMotionSequences, 0x3F},
    {"kuri_0.anm.arc", "kuri_0_subact.arc", "kuri_0_subanm.arc", kuriMotionSequences, 0x3F},
    {"hyu_0.anm.arc", "hyu_0_subact.arc", "hyu_0_subanm.arc", hyuMotionSequences0, 0x01},
    {"hyu_1.anm.arc", "hyu_1_subact.arc", "hyu_1_subanm.arc", hyuMotionSequences1, 0x02},
    {"hyu_2.anm.arc", "hyu_2_subact.arc", "hyu_2_subanm.arc", hyuMotionSequences2, 0x04},
    {"hyu_3.anm.arc", "hyu_3_subact.arc", "hyu_3_subanm.arc", hyuMotionSequences3, 0x38},
    {"gura_0.anm.arc", "gura_0_subact.arc", "gura_0_subanm.arc", guraMotionSequences, 0x3F},
    {"san_0.anm.arc", "san_0_subact.arc", "san_0_subanm.arc", sanMotionSequences, 0x3F},
    {"keit_0.anm.arc", "keit_0_subact.arc", "keit_0_subanm.arc", keitMotionSequences0, 0x07},
    {"keit_1.anm.arc", "keit_1_subact.arc", "keit_1_subanm.arc", keitMotionSequences1, 0x38},
    {"gari_0.anm.arc", "gari_0_subact.arc", "gari_0_subanm.arc", gariMotionSequences, 0x3F},
    {"nina_0.anm.arc", "nina_0_subact.arc", "nina_0_subanm.arc", ninaMotionSequences, 0x03},
    {"daril_0.anm.arc", "daril_0_subact.arc", "daril_0_subanm.arc", darilMotionSequences, 0x3F},
    {"gusu_0.anm.arc", "gusu_0_subact.arc", "gusu_0_subanm.arc", gusuMotionSequences0, 0x3F},
    {"gusu_1.anm.arc", "gusu_1_subact.arc", "gusu_1_subanm.arc", gusuMotionSequences1, 0x00},
    {"gusu_2.anm.arc", "gusu_2_subact.arc", "gusu_2_subanm.arc", gusuMotionSequences2, 0x00},
    {"godi_0.anm.arc", "godi_0_subact.arc", "godi_0_subanm.arc", godiMotionSequences, 0x3F},
    {"kese_0.anm.arc", "kese_0_subact.arc", "kese_0_subanm.arc", keseMotionSequences, 0x3F},
    {"pasa_0.anm.arc", "pasa_0_subact.arc", "pasa_0_subanm.arc", pasaMotionSequences, 0x3F},
    {"moi_0.anm.arc", "moi_0_subact.arc", "moi_0_subanm.arc", moiMotionSequences0, 0x3F},
    {"moi_1.anm.arc", "moi_1_subact.arc", "moi_1_subanm.arc", moiMotionSequences1, 0x00},
    {"tei_0.anm.arc", "tei_0_subact.arc", "tei_0_subanm.arc", teiMotionSequences, 0x3F},
    {"ru_0.anm.arc", "ru_0_subact.arc", "ru_0_subanm.arc", ruMotionSequences, 0x3F},
    {"nami_0.anm.arc", "nami_0_subact.arc", "nami_0_subanm.arc", namiMotionSequences0, 0x3F},
    {"nami_1.anm.arc", "nami_1_subact.arc", "nami_1_subanm.arc", namiMotionSequences1, 0x00},
    {"rock_0.anm.arc", "rock_0_subact.arc", "rock_0_subanm.arc", rockMotionSequences, 0x3F},
    {"gafa_0.anm.arc", "gafa_0_subact.arc", "gafa_0_subanm.arc", gafaMotionSequences0, 0x3F},
    {"gafa_1.anm.arc", "gafa_1_subact.arc", "gafa_1_subanm.arc", gafaMotionSequences1, 0x3F},
    {"mumu_0.anm.arc", "mumu_0_subact.arc", "mumu_0_subanm.arc", mumuMotionSequences0, 0x3F},
    {"mumu_1.anm.arc", "mumu_1_subact.arc", "mumu_1_subanm.arc", mumuMotionSequences1, 0x00},
    {"kart_0.anm.arc", "kart_0_subact.arc", "kart_0_subanm.arc", kartMotionSequences, 0x3F},
    {"flora_0.anm.arc", "flora_0_subact.arc", "flora_0_subanm.arc", floraMotionSequences, 0x3F},
    {"besu_0.anm.arc", "besu_0_subact.arc", "besu_0_subanm.arc", besuMotionSequences, 0x3F},
    {"mash_0.anm.arc", "mash_0_subact.arc", "mash_0_subanm.arc", mashMotionSequences, 0x3F},
    {"sepi_0.anm.arc", "sepi_0_subact.arc", "sepi_0_subanm.arc", sepiMotionSequences0, 0x3F},
    {"sepi_1.anm.arc", "sepi_1_subact.arc", "sepi_1_subanm.arc", sepiMotionSequences1, 0x00},
    {"pado_0.anm.arc", "pado_0_subact.arc", "pado_0_subanm.arc", padoMotionSequences0, 0x00},
    {"pado_1.anm.arc", "pado_1_subact.arc", "pado_1_subanm.arc", padoMotionSequences1, 0x3F},
    {"koro1_0.anm.arc", "koro1_0_subact.arc", "koro1_0_subanm.arc", koro1MotionSequences, 0x3F},
    {"koro2_0.anm.arc", "koro2_0_subact.arc", "koro2_0_subanm.arc", koro2MotionSequences, 0x3F},
    {"koro3_0.anm.arc", "koro3_0_subact.arc", "koro3_0_subanm.arc", koro3MotionSequences, 0x3F},
    {"mkmk_0.anm.arc", "mkmk_0_subact.arc", "mkmk_0_subanm.arc", mkmkMotionSequences, 0x3F},
    {"ban_0.anm.arc", "ban_0_subact.arc", "ban_0_subanm.arc", banMotionSequences, 0x3F},
    {"hi.anm.arc", "hi_subact.arc", "hi_subanm.arc", hiActorMotionSequences, 0x00},
    {"cow0.anm.arc", "cow0_subact.arc", "cow0_subanm.arc", cowMotionSequences0, 0x3F},
    {"cow1.anm.arc", "cow1_subact.arc", "cow1_subanm.arc", cowMotionSequences1, 0x3F},
    {"uma.anm.arc", "uma_subact.arc", "uma_subanm.arc", horseMotionSequences, 0x3F},
    {"sheep2.anm.arc", "sheep2_subact.arc", "sheep2_subanm.arc", sheepGoatMotionSequences, 0x3F},
    {"cock1.anm.arc", "cock1_subact.arc", "cock1_subanm.arc", chickenMotionSequences, 0x3F},
    {"duck1.anm.arc", "duck1_subact.arc", "duck1_subanm.arc", duckMotionSequences, 0x3F},
    {"dog0.anm.arc", "dog0_subact.arc", "dog0_subanm.arc", dogMotionSequences, 0x00},
    {"dog1.anm.arc", "dog1_subact.arc", "dog1_subanm.arc", dogMotionSequences, 0x3F},
    {"cat.anm.arc", "cat_subact.arc", "cat_subanm.arc", catMotionSequences, 0x3F},
    {"lizard.anm.arc", "lizard_subact.arc", "lizard_subanm.arc", lizardMotionSequences, 0x00},
    {"tanu.anm.arc", "tanu_subact.arc", "tanu_subanm.arc", tanukiMotionSequences, 0x00},
    {"kame.anm.arc", "kame_subact.arc", "kame_subanm.arc", turtleMotionSequences, 0x00},
    {"owl.anm.arc", "owl_subact.arc", "owl_subanm.arc", owlMotionSequences, 0x00},
    {"dar_0.anm.arc", "dar_0_subact.arc", "dar_0_subanm.arc", darActorMotionSequences, 0x00},
    {"mouse.anm.arc", "mouse_subact.arc", "mouse_subanm.arc", mouseMotionSequences, 0x00},
    {NULL, NULL, NULL, NULL, 0},
};

const char* wildAnimalMotionPaths[5] = {
    "lizard.anm.arc", "tanu.anm.arc", "kame.anm.arc", "owl.anm.arc", "mouse.anm.arc",
};

#pragma push
#pragma section const_type ".data"
extern const char wildAnimalMotionCacheKey[] = "@wildanimal-motion";
#pragma pop

// Action rows index the player sequence table. 0xFFFF marks unused combinations.
const MotionTables motionActionTables = {
    // Bank by actor and chapter.
    {
        {0, 0, 0, 0, 0, 0}, {1, 1, 2, 3, 3, 3}, {48, 48, 48, 48, 48, 48},
        {42, 42, 42, 42, 42, 42}, {37, 37, 37, 37, 37, 37}, {33, 33, 33, 33, 33, 33},
        {44, 44, 44, 44, 44, 44}, {7, 7, 7, 7, 7, 7}, {8, 8, 8, 8, 8, 8},
        {10, 10, 11, 11, 11, 11}, {13, 13, 13, 13, 13, 13}, {14, 14, 14, 14, 14, 14},
        {15, 15, 15, 15, 15, 15}, {16, 17, 18, 19, 19, 19}, {20, 20, 20, 20, 20, 20},
        {21, 21, 21, 21, 21, 21}, {22, 22, 22, 23, 23, 23}, {24, 24, 24, 24, 24, 24},
        {25, 25, 25, 25, 25, 25}, {26, 26, 26, 26, 26, 26}, {27, 27, 27, 27, 27, 27},
        {30, 30, 30, 30, 30, 30}, {31, 31, 31, 31, 31, 31}, {32, 32, 32, 32, 32, 32},
        {35, 35, 35, 35, 35, 35}, {36, 36, 36, 36, 36, 36}, {39, 39, 39, 39, 39, 39},
        {40, 40, 40, 40, 40, 40}, {45, 45, 45, 45, 45, 45}, {46, 46, 46, 46, 46, 46},
        {47, 47, 47, 47, 47, 47}, {51, 51, 51, 51, 51, 51}, {52, 52, 52, 52, 52, 52},
        {53, 53, 53, 53, 53, 53}, {54, 54, 54, 54, 54, 54}, {55, 55, 55, 55, 55, 55},
        {56, 56, 56, 56, 56, 56}, {71, 71, 71, 71, 71, 71}, {57, 57, 57, 57, 57, 57},
        {65, 65, 65, 65, 65, 65}, {65, 65, 65, 65, 65, 65}, {66, 66, 66, 66, 66, 66},
        {66, 66, 66, 66, 66, 66}, {66, 66, 66, 66, 66, 66}, {67, 67, 67, 67, 67, 67},
        {72, 72, 72, 72, 72, 72}, {68, 68, 68, 68, 68, 68}, {69, 69, 69, 69, 69, 69},
        {70, 70, 70, 70, 70, 70},
    },
    {0, 0},
    // Actions 0 to 17, basic.
    {
        {0, 1, 2, 3},
        {4, 5, 6, 7},
        {8, 9, 10, 11},
        {16, 17, 18, 19},
        {20, 23, 26, 29},
        {21, 24, 27, 30},
        {22, 25, 28, 31},
        {128, 129, 130, 131},
        {120, 120, 122, 120},
        {124, 124, 126, 124},
        {132, 133, 134, 135},
        {136, 137, 0xFFFF, 0xFFFF},
        {132, 133, 134, 135},
        {0, 133, 134, 135},
        {252, 0xFFFF, 0xFFFF, 0xFFFF},
        {12, 13, 14, 15},
        {275, 276, 277, 0xFFFF},
        {278, 279, 280, 0xFFFF},
    },
    // Actions 18 to 24, carry.
    {
        {32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43},
        {45, 46, 47, 48, 45, 46, 49, 50, 51, 52, 53},
        {54, 55, 57, 56, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {58, 59, 61, 60, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {62, 63, 65, 64, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {68, 69, 71, 70, 66, 67, 73, 74, 75, 76, 77},
        {80, 81, 83, 82, 78, 79, 85, 86, 87, 88, 89},
    },
    0,
    // Actions 25 to 30, alternate.
    {
        {97, 91, 97},
        {98, 92, 98},
        {99, 93, 99},
        {110, 102, 118},
        {111, 103, 119},
        {112, 104, 112},
    },
    // Actions 31 to 32, mode.
    {
        {140, 141, 142},
        {143, 144, 145},
    },
    // Actions 33 to 36, item.
    {
        {147, 146},
        {266, 264},
        {267, 265},
        {161, 160},
    },
    // Actions 37 to 56, tool.
    {
        {98, 98, 98, 98, 98, 98, 98, 98, 98, 98, 98},
        {192, 192, 192, 192, 194, 194, 197, 197, 197, 197, 119},
        {193, 193, 193, 193, 195, 195, 198, 198, 0xFFFF, 0xFFFF, 0xFFFF},
        {203, 203, 203, 203, 206, 206, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 203},
        {204, 204, 204, 204, 207, 207, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 204},
        {205, 205, 205, 205, 208, 208, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 205},
        {210, 210, 210, 210, 210, 210, 211, 211, 211, 211, 211},
        {212, 213, 213, 212, 213, 213, 215, 215, 0xFFFF, 0xFFFF, 0xFFFF},
        {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 216, 216, 0xFFFF, 0xFFFF, 0xFFFF},
        {219, 219, 219, 0xFFFF, 0xFFFF, 228, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {222, 222, 222, 0xFFFF, 0xFFFF, 232, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {220, 220, 220, 0xFFFF, 0xFFFF, 229, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {221, 221, 221, 0xFFFF, 0xFFFF, 230, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {223, 223, 223, 0xFFFF, 0xFFFF, 233, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {224, 224, 224, 0xFFFF, 0xFFFF, 234, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {226, 226, 226, 0xFFFF, 0xFFFF, 236, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {225, 225, 225, 0xFFFF, 0xFFFF, 235, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {227, 227, 227, 0xFFFF, 0xFFFF, 237, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
        {241, 242, 242, 241, 242, 242, 243, 243, 243, 243, 243},
        {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF},
    },
};

// Horse actions with alternate variants.
extern const u8 horseActionIndices[26][2] = {
    {0, 2}, {1, 3}, {4, 4}, {5, 5}, {18, 18}, {7, 8}, {27, 27}, {15, 17}, {0, 2}, {10, 11},
    {25, 25}, {18, 18}, {16, 17}, {19, 19}, {20, 21}, {22, 22}, {32, 32}, {31, 31}, {30, 30},
    {29, 29}, {28, 28}, {6, 6}, {9, 9}, {33, 33}, {34, 35}, {12, 12},
};

// Cow actions in cow1 and cow0 order.
extern const u8 cowActionIndices[31][4] = {
    {0, 0, 0, 0}, {1, 4, 1, 4}, {3, 2, 3, 2}, {5, 5, 0, 0}, {6, 6, 5, 5}, {7, 8, 5, 5},
    {9, 9, 6, 6}, {10, 11, 7, 8}, {12, 12, 9, 9}, {13, 13, 9, 9}, {14, 14, 0, 0}, {15, 15, 0, 0},
    {16, 16, 0, 0}, {17, 17, 0, 0}, {18, 18, 0, 0}, {19, 19, 0, 0}, {20, 20, 0, 0}, {21, 21, 0, 0},
    {22, 22, 0, 0}, {23, 23, 0, 0}, {24, 24, 0, 0}, {25, 25, 0, 0}, {26, 26, 10, 10},
    {27, 27, 10, 10}, {28, 30, 11, 11}, {29, 29, 12, 13}, {31, 31, 0, 0}, {32, 33, 14, 15},
    {34, 34, 0, 0}, {35, 35, 16, 16}, {36, 36, 16, 16},
};

// Sheep actions.
extern const u8 sheepActionIndices[28] = {
    0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 22, 22, 25,
    26, 20,
};

// Chicken and duck actions.
extern const u8 poultryActionIndices[18][2] = {
    {0, 0}, {1, 1}, {2, 2}, {13, 12}, {4, 4}, {10, 9}, {11, 10}, {5, 5}, {8, 7}, {7, 7}, {14, 13},
    {15, 9}, {12, 11}, {6, 6}, {9, 8}, {3, 3}, {1, 14}, {4, 15},
};

// Resident motions by bank, starting at bank 1.
extern const u8 residentActionIndices[56][7] = {
    {0, 2, 0, 0, 0, 3, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 1, 1, 1, 1, 1, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 2, 2, 2, 2, 0},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 2, 1},
    {0, 1, 2, 1, 1, 1, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 0, 5, 2, 3, 0, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 0, 0, 0, 0, 0, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 1, 3, 2, 2, 1, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 0, 0, 0, 0, 0, 0}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 0, 0, 0, 0, 0, 0}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 2, 1}, {0, 2, 5, 3, 4, 6, 1},
    {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1}, {0, 2, 5, 3, 4, 6, 1},
};

extern const u8 residentMotionOverrides[4][4][3] = {
    {{9, 10, 11}, {12, 13, 14}, {18, 19, 20}, {15, 16, 17}},
    {{11, 12, 13}, {14, 15, 16}, {20, 21, 22}, {17, 18, 19}},
    {{10, 11, 12}, {13, 14, 15}, {19, 20, 21}, {16, 17, 18}},
    {{10, 11, 12}, {13, 14, 15}, {19, 20, 21}, {16, 17, 18}},
};

const ResidentMotionSlots residentMotionSlots = {
    // Up to six banks per resident. 74 marks unused slots.
    {
        {74, 74, 74, 74, 74, 74}, {1, 2, 3, 4, 5, 6}, {48, 49, 74, 74, 74, 74},
        {42, 43, 74, 74, 74, 74}, {37, 38, 74, 74, 74, 74}, {33, 34, 74, 74, 74, 74},
        {44, 74, 74, 74, 74, 74}, {7, 74, 74, 74, 74, 74}, {8, 9, 74, 74, 74, 74},
        {10, 11, 12, 74, 74, 74}, {13, 74, 74, 74, 74, 74}, {14, 74, 74, 74, 74, 74},
        {15, 74, 74, 74, 74, 74}, {16, 17, 18, 19, 74, 74}, {20, 74, 74, 74, 74, 74},
        {21, 74, 74, 74, 74, 74}, {22, 23, 74, 74, 74, 74}, {24, 74, 74, 74, 74, 74},
        {25, 74, 74, 74, 74, 74}, {26, 74, 74, 74, 74, 74}, {27, 28, 29, 74, 74, 74},
        {30, 74, 74, 74, 74, 74}, {31, 74, 74, 74, 74, 74}, {32, 74, 74, 74, 74, 74},
        {35, 74, 74, 74, 74, 74}, {36, 74, 74, 74, 74, 74}, {39, 74, 74, 74, 74, 74},
        {40, 41, 74, 74, 74, 74}, {45, 74, 74, 74, 74, 74}, {46, 74, 74, 74, 74, 74},
        {47, 74, 74, 74, 74, 74}, {50, 51, 74, 74, 74, 74}, {52, 74, 74, 74, 74, 74},
        {53, 74, 74, 74, 74, 74}, {54, 74, 74, 74, 74, 74}, {55, 74, 74, 74, 74, 74},
        {56, 74, 74, 74, 74, 74},
    },
    {0, 0},
    // Column and condition pairs.
    {
        {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 7},
    },
    {0, 0},
    // Variants by child bank and condition column.
    {
        {84, 93, 90, 87, 67, 100, 255},
        {73, 255, 255, 255, 56, 60, 51},
        {69, 255, 255, 255, 57, 61, 53},
    },
    {0, 0, 0},
};

// Held items for son_0.
extern const HeldItemSet childHeldItemsBank1[7] = {
    {{66, 67, 68, 255, 255}, 4, {1118, 1120, 1122, 1124}},
    {{83, 84, 85, 255, 255}, 1, {1127}},
    {{86, 87, 88, 255, 255}, 3, {1115, 1116, 1117}},
    {{89, 90, 91, 255, 255}, 1, {1128}},
    {{92, 93, 94, 95, 255}, 1, {1113}},
    {{31, 52, 255, 255, 255}, 5, {1185, 1151, 1199, 1207, 1152}},
    {{32, 255, 255, 255, 255}, 5, {1241, 1224, 1190, 1195, 1191}},
};

// Held items for son_1.
extern const HeldItemSet childHeldItemsBank2[4] = {
    {{50, 51, 52, 53, 255}, 1, {1266}},
    {{55, 56, 57, 58, 59}, 4, {1118, 1120, 1122, 1124}},
    {{72, 73, 74, 75, 76}, 4, {1118, 1120, 1122, 1124}},
    {{34, 255, 255, 255, 255}, 5, {1185, 1151, 1199, 1207, 1152}},
};

// Held items for son_2.
extern const HeldItemSet childHeldItemsBank3[4] = {
    {{52, 53, 54, 55, 255}, 1, {1266}},
    {{56, 57, 58, 59, 60}, 3, {1115, 1116, 1117}},
    {{68, 69, 70, 71, 72}, 4, {1118, 1120, 1122, 1124}},
    {{34, 255, 255, 255, 255}, 5, {1185, 1151, 1199, 1207, 1152}},
};

extern const HeldItemGroup childHeldItemGroups[3] = {
    {7, childHeldItemsBank1},
    {4, childHeldItemsBank2},
    {4, childHeldItemsBank3},
};

extern const u8 childMotionVariant4[3] = {16, 19, 19};
extern const u8 childMotionVariant5[3] = {15, 18, 18};
extern const u8 childCondition8Variants[3] = {31, 34, 34};
extern const u8 childCondition9Variants[3] = {32, 35, 35};
extern const u8 resident13Condition13Variants[4] = {10, 10, 10, 9};
extern const u8 childCondition15Variants[3][2] = {{21, 22}, {24, 25}, {24, 25}};
#ifdef AWL_HOST
// The fourth bank reads the trailing zero from the original four-byte table.
extern const u8 resident13Condition18Variants[4] = {7, 7, 7, 0};
#else
extern const u8 resident13Condition18Variants[3] = {7, 7, 7};
#endif
extern const u8 resident13Condition19Variants[4] = {9, 9, 9};
}
