#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
void FormatSupplyOrderQuote(OrderMenu*);

void RefreshSupplyOrderQuote(OrderMenu* self) {
    FormatSupplyOrderQuote(self);
    SetListMenuEntries(&self->choices, self->labels, self->prices, self->steps[self->depth].count);
}
}
} // namespace OrderChoices
#else
#include "game/Field.h"

extern "C" {
void FormatSupplyOrderQuote(void*);
void SetListMenuEntries(void*, void*, void*, s32);

void RefreshSupplyOrderQuote(u8* self) {
    FormatSupplyOrderQuote(self);
    SetListMenuEntries(self + 0x3CF8, self + 0x45B0, self + 0x4610,
                Field<u8>((self + (Field<s32>(self, 0x4780) * 0x10)), 0x467E));
}
}
#endif
