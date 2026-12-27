#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/ShopMenu.h"
#endif

extern "C" {

#ifdef AWL_HOST
void BeginShopMenuInput(ShopMenu* self) { self->state = 3; }
#else
void BeginShopMenuInput(void* self) { Field<u32>(self, 0x7984) = 3; }
#endif

void IgnoreRegisterButton() {}

void IgnoreRegisterScroll() {}

void IgnoreRegisterFocus() {}

#ifndef AWL_HOST
void ConstructRegisterRecord(void* self) { Field<u32>(self, 4) = 0; }
#endif

} // extern "C"
