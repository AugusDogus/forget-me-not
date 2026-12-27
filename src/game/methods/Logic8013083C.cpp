#include "dolphin/gx/GXStruct.h"

extern "C" {
extern GXColor environmentSunlightColor;

void SetEnvironmentSunlightColor(void*, GXColor color) {
    environmentSunlightColor.r = color.r;
    environmentSunlightColor.g = color.g;
    environmentSunlightColor.b = color.b;
    environmentSunlightColor.a = color.a;
}
}
