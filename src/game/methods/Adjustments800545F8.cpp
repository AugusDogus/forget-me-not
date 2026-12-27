#include "game/Item.h"
#include "game/OrderList.h"

extern "C" {
void ClearSupplyOrderSlot(OrderList* self, s32 index) {
    self->data.supplies[index] = 0;
}

void SetOrderSelectionSlot(OrderSelection* self, s32 item, s16 quantity, u16 index) {
    self->slots[index].item = item;
    self->slots[index].quantity = quantity;
}

void ClearOrderSelectionSlot(OrderSelection* self, u16 index) {
    self->slots[index].item = NoItem;
    self->slots[index].quantity = 0;
}
}
