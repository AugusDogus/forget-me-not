#include "dolphin/gx/GXTev.h"
#include "game/DisplayObject.h"
#include "game/Field.h"

extern "C" {
void SetDisplayMaterialCallback(MaterialCallback);
void ConfigureSolidColorMaterial(MaterialState*);
void ConfigureWaterTintMaterial(MaterialState*);
extern Mtx lbl_803179C0;
extern Mtx lbl_803179F0;

void UpdateEraseProjection(void*, const Mtx view) {
    PSMTXConcat(lbl_803179C0, view, lbl_803179F0);
}

void ApplySolidColorShader(void* self) {
    SetDisplayMaterialCallback(ConfigureSolidColorMaterial);
    GXSetTevColor(GX_TEVREG0, Field<GXColor>(self, 4));
}

void ApplyWaterTintShader(void* self) {
    SetDisplayMaterialCallback(ConfigureWaterTintMaterial);
    GXSetTevColor(GX_TEVREG0, Field<GXColor>(self, 4));
}
}
