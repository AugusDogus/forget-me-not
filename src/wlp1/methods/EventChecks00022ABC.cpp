#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
s32 GetFarmToolId(u16);
bool HasToolOrUpgrade(s32);
OrderList* SetAnimalPurchaseOrder(OrderList&, s32);
void ClearBreedingOrder(OrderList&);

s32 CountUnownedOrderTools() {
    s32 missing = 0;
    for (s32 i = 0; i < 8; ++i) {
        if (!HasToolOrUpgrade(GetFarmToolId(i))) {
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
    ClearBreedingOrder(*pending);
}
}
} // namespace OrderChoices
