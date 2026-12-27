#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"
#endif

extern "C" {

s32 DrawOrderMenu() { return 0; }

#ifdef AWL_HOST
void ActivateOrderMenuInput(OrderChoices::OrderMenu* self) { self->mode = 3; }
#else
void ActivateOrderMenuInput(void* self) { Field<u32>(self, 0x459C) = 3; }
#endif

void IgnoreOrderMenuButton() {}

void IgnoreOrderMenuScroll() {}

void IgnoreOrderMenuFocus() {}

} // extern "C"
