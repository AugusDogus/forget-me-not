#include "dolphin/gx/GXStruct.h"

struct Point {
    f32 x, y;
};

extern const u32 consoleMoveFlag = 1;
extern const u32 consoleFadeFlag = 2;
extern const u32 consoleScaleFlag = 4;
extern const u32 consoleSpinZFlag = 8;
extern const u32 consoleSpinYFlag = 16;

extern const Point clippedLabelOffset = {-50.0f, 52.0f};
extern const GXColor rucksackOpenBlack = {0, 0, 0, 255};
extern const GXColor rucksackCloseBlack = {0, 0, 0, 255};
extern const Point mapMenuCorner = {-320.0f, -240.0f};
extern const GXColor mapMenuOpenBlack = {0, 0, 0, 255};
extern const GXColor mapMenuCloseBlack = {0, 0, 0, 255};

#ifdef __MWERKS__
#pragma explicit_zero_data on
#endif

extern const u32 cancelledChoice = 0xFFFFFFFF;
extern const f32 quantitySelectorX = 0.0f;
extern const f32 quantitySelectorY = 0.0f;
extern const s32 cancelledQuantity = -1;

extern const GXColor fadeColors[2] = {
    {0, 0, 0, 255},
    {255, 255, 255, 255},
};

// Label and menu renderers take packed RGBA colors.
extern const u32 labelWhite = 0xFFFFFFFF;
extern const u32 labelBlack = 0x000000FF;
extern const u32 labelBlue = 0x0000FFFF;
extern const u32 labelRed = 0xFF0000FF;
extern const u32 labelTransparent = 0x00000000;
extern const u32 menuForeground = 0xFFFFFFFF;
extern const u32 menuShadow = 0x000000FF;
extern const u32 alternateMenuForeground = 0x0F0700FF;
extern const u32 alternateMenuShadow = 0x1D1E0F1F;
