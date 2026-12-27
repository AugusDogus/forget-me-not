#ifdef AWL_HOST
#include "wlp1/OrderPrices.h"

namespace OrderChoices {
ProductPriceSlot::ProductPriceSlot() : TextPriceSlot(5) {}

AlternatePriceSlot::AlternatePriceSlot() : TextPriceSlot(OrderList::NoKind, 1) {}
} // namespace OrderChoices
#else
#include "game/OrderSlots.h"

ProductPriceSlot::ProductPriceSlot() : id(5), value(0), name(1), price(12, orderSlotDepth) {
    style = 0;
    SetMenuLabelColors(&name, labelWhite, labelBlack);
    InitPrice(price);
}

AlternatePriceSlot::AlternatePriceSlot() : id(31), value(0), name(1), price(12, orderSlotDepth) {
    style = 1;
    SetMenuLabelColors(&name, labelWhite, labelBlack);
    InitPrice(price);
}
#endif
