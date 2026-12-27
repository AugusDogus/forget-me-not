#include "dolphin/types.h"

extern const u8 layerJoints[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
extern const u8 fruitJoints[32] = {
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26,
    27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42,
};
extern const f32 swayStrength[3] = {0.7f, 1.1f, 1.5f};
extern const u32 fruitTints[3] = {0, 0x50F030F0, 0xFFFFFFFF};
extern const u16 treeTextures[6] = {1, 2, 3, 4, 5, 0};
extern const s8 treeStages[40] = {
    4, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    3, 4, 4, 4, 4, 4, 4, 4, 4, 4,
};
extern const s8 soilTextures[3][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {8, 9, 10, 11}};
extern const u32 soilTints[4] = {0xFFFFFFFF, 0xC8C8C8FF, 0xBEBEBEFF, 0xAAAAAAFF};
