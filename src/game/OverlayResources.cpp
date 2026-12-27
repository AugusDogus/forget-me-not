#include "game/Agc.h"

s32 demoState;

AgcHeader* operationGuide;
TexturePalette* operationGuideTextures;
AgcHeader* shortcutGuide;
TexturePalette* shortcutTextures;

s32 doorMessage;
s32 doorMessageDetail;

// The guide and rucksack startup routines register these AGCs.
static Agc operationGuideAgc;
static Agc shortcutAgc;
static Agc rucksackAgc;

Vec menuCorners[4];
