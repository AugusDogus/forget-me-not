#include "game/DisplayObject.h"

struct ColorPass {
    virtual ~ColorPass();
    GXColor color;
};

struct WaterTint {
    virtual ~WaterTint();
    GXColor color;
};

extern "C" {
void GXSetNumIndStages(s32);
void GXSetTevDirect(s32);
extern u8* tileEdgeTextureData;

void ResetEraseShader() {
    SetMaterialCallback(NULL);
    SetStageCallback(NULL);
}

void ResetSolidColorShader() {
    SetMaterialCallback(NULL);
}

void* SetSolidPassColor(ColorPass* pass, GXColor* color) {
    pass->color.r = color->r;
    pass->color.g = color->g;
    pass->color.b = color->b;
    pass->color.a = color->a;
    return pass;
}

void ResetWaterTintShader() {
    SetMaterialCallback(NULL);
}

void SetWaterTintColor(WaterTint* tint, GXColor* color) {
    tint->color.r = color->r;
    tint->color.g = color->g;
    tint->color.b = color->b;
    tint->color.a = color->a;
}

void ReleaseTileEdgeTexture() {
    delete[] tileEdgeTextureData;
    tileEdgeTextureData = NULL;
}

void ResetTileEdgeShader() {
    GXSetNumIndStages(0);
    GXSetTevDirect(1);
}
}
