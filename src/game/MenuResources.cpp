#include "dolphin/gx/GXStruct.h"
#include "game/Agc.h"

GXColor previewLight = {245, 240, 230, 255};
GXColor previewAmbient = {130, 100, 50, 40};
GXColor itemLight = {245, 240, 230, 255};
GXColor itemAmbient = {130, 100, 50, 40};

AgcHeader* commonMenuHeader;
TexturePalette* commonMenuTextures;
AgcHeader* alternateMenuHeader;
TexturePalette* alternateMenuTextures;
Agc* activeMenu;

AgcHeader* rucksackHeader;
TexturePalette* rucksackTextures;
AgcHeader* mapMenuHeader;
TexturePalette* mapMenuTextures;
