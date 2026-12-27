#include "game/Field.h"

extern "C" {

void BeginShopMenuInput(void* self) { Field<u32>(self, 0x7984) = 3; }

void IgnoreRegisterButton() {}

void IgnoreRegisterScroll() {}

void IgnoreRegisterFocus() {}

void ConstructRegisterRecord(void* self) { Field<u32>(self, 4) = 0; }

} // extern "C"
