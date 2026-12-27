#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
#ifdef AWL_HOST
OrderList* AddFacilityUpgradeOrder(OrderList*, s32);
void ClearFacilityUpgradeOrders(OrderList*);
#else
OrderList* AddFacilityUpgradeOrder(OrderList&, s32);
void ClearFacilityUpgradeOrders(OrderList&);
#endif

void PrepareFacilityOrder(OrderMenu* self, OrderSelection* pending) {
    const OrderStep& step = self->steps[self->confirmed];
#ifdef AWL_HOST
    ClearFacilityUpgradeOrders(pending);
    AddFacilityUpgradeOrder(pending, self->tools[step.selection]);
#else
    ClearFacilityUpgradeOrders(*pending);
    AddFacilityUpgradeOrder(*pending, self->tools[step.selection]);
#endif
}
}
} // namespace OrderChoices
