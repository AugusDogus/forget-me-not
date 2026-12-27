#include "game/Field.h"

extern "C" {

s32 DrawOrderMenu() { return 0; }

void ActivateOrderMenuInput(void* self) { Field<u32>(self, 0x459C) = 3; }

void IgnoreOrderMenuButton() {}

void IgnoreOrderMenuScroll() {}

void IgnoreOrderMenuFocus() {}

} // extern "C"
