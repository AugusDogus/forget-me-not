#include "game/Field.h"

#ifdef AWL_HOST
#include "game/FieldView.h"
typedef FieldView* HorseCamera;
#else
typedef s32 HorseCamera;
#endif

extern "C" {
#ifdef AWL_HOST
void RefreshFieldCameraPlane(FieldView*);
void AdjustFieldCameraForTerrain(FieldView*);
bool AdvanceFieldCameraPosition(FieldView*);
#else
void RefreshFieldCameraPlane(s32);
void AdjustFieldCameraForTerrain(s32);
void AdvanceFieldCameraPosition(s32);
extern s32 gFieldView;
#endif

void UpdateHorseMountCamera() {
    HorseCamera value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void fn_800A944C() {
    HorseCamera value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void UpdateHorseDismountCamera() {
    HorseCamera value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void fn_800A95EC() {
    HorseCamera value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}
}
