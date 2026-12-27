#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
OrderList* AddFacilityUpgradeOrder(OrderList&, s32);
void ClearFacilityUpgradeOrders(OrderList&);

void PrepareFacilityOrder(OrderMenu* self, OrderSelection* pending) {
    const OrderStep& step = self->steps[self->confirmed];
    ClearFacilityUpgradeOrders(*pending);
    AddFacilityUpgradeOrder(*pending, self->tools[step.selection]);
}
}
} // namespace OrderChoices
