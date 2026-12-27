#include "game/Field.h"

extern "C" {
void RefreshFieldCameraPlane(s32);
void AdjustFieldCameraForTerrain(s32);
void AdvanceFieldCameraPosition(s32);
extern s32 gFieldView;

void UpdateHorseMountCamera() {
    s32 value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void fn_800A944C() {
    s32 value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void UpdateHorseDismountCamera() {
    s32 value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}

void fn_800A95EC() {
    s32 value;

    value = gFieldView;
    AdvanceFieldCameraPosition(value);
    RefreshFieldCameraPlane(value);
    AdjustFieldCameraForTerrain(value);
}
}
