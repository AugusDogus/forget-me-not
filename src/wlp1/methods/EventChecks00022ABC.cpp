#include "wlp1/OrderScreen.h"
#ifdef AWL_HOST
#include "game/OrderCatalog.h"
#include "game/Rucksack.h"
#include "game/Storage.h"
#endif

namespace OrderChoices {
#ifdef AWL_HOST
static void SetAnimalPurchaseOrder(OrderList& order, s32 kind) {
    if (kind < FarmOrders::FirstBreeding) order.data.purchase = kind;
}
#endif

extern "C" {
#ifdef AWL_HOST
void ClearBreedingOrder(OrderList*);
#else
s32 GetFarmToolId(u16);
bool HasToolOrUpgrade(s32);
OrderList* SetAnimalPurchaseOrder(OrderList&, s32);
void ClearBreedingOrder(OrderList&);
#endif

s32 CountUnownedOrderTools() {
    s32 missing = 0;
    for (s32 i = 0; i < 8; ++i) {
#ifdef AWL_HOST
        if (!HasTool(FarmToolId(i))) {
#else
        if (!HasToolOrUpgrade(GetFarmToolId(i))) {
#endif
            ++missing;
        }
    }
    return missing;
}

void PrepareAnimalPurchaseOrder(OrderMenu* self, OrderSelection* pending) {
    const OrderStep& step = self->steps[self->confirmed];
    switch (step.kind) {
    case CattlePurchase:
        SetAnimalPurchaseOrder(*pending, lbl_2_rodata_12CC[step.selection]);
        break;
    case SheepPurchase:
        SetAnimalPurchaseOrder(*pending, 24);
        break;
    case ChickenPurchase:
        if (step.selection == 0) {
            SetAnimalPurchaseOrder(*pending, 25);
        } else {
            SetAnimalPurchaseOrder(*pending, 26);
        }
        break;
    }
#ifdef AWL_HOST
    ClearBreedingOrder(pending);
#else
    ClearBreedingOrder(*pending);
#endif
}
}
} // namespace OrderChoices
