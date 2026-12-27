#include "dolphin/gx/GXStruct.h"

extern "C" {
GXColor lbl_803493D8;
f32 brightness;
GXColor environmentAmbientColor;
GXColor sunlight;

void SetEnvironmentShadeColor(void*, GXColor color) {
    lbl_803493D8 = color;
}

void SetEnvironmentAmbientColor(void*, GXColor color) {
    environmentAmbientColor.r = color.r;
    environmentAmbientColor.g = color.g;
    environmentAmbientColor.b = color.b;
    environmentAmbientColor.a = color.a;
}
}
