#include "game/Field.h"

extern "C" {

void SkipCropOutFocusUpdate() {}

void IgnoreCropOutTabSelection() {}

void IgnoreCropOutTabScroll() {}

void SkipCookingFocusUpdate() {}

void IgnoreCookingTabSelection() {}

void IgnoreCookingTabScroll() {}

void IgnoreCookingHeldItemSelection() {}

void IgnoreBreedingFocusUpdate() {}

void IgnoreBreedingTabSelection() {}

void IgnoreBreedingTabScroll() {}

void IgnoreBreedingHeldItem() {}

s32 SkipStorageWindowDraw() { return 0; }

void BeginStorageInput(void* self) { Field<u32>(self, 0x4DBC) = 3; }

} // extern "C"
