#include "game/Field.h"
#include "game/Memory.h"
#include "game/OrderList.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/RoomActors.h"
#endif

extern "C" {
s32 GetPoultryOrderIndex(s32);
extern void* roomActorsAlias;
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);

void SetPoultrySaleOrder(OrderList* self, const u8* name, s32 variant, s8 slot) {
    memcpy(self->data.sale.name.text, name, sizeof(self->data.sale.name.text));
    self->data.sale.kind = GetPoultryOrderIndex(variant);
    self->data.sale.slot = slot;
}

void ClearAnimalSaleOrder(OrderList* self) {
    memset(self->data.sale.name.text, 0, sizeof(self->data.sale.name.text));
    self->data.sale.field10 = 0;
    self->data.sale.kind = OrderList::NoKind;
    self->data.sale.slot = -1;
}

void ClearChildRoomEvent() {
#ifdef AWL_HOST
    roomActors->childActionTicks = 0;
    gRuntimeState->field576 = false;
#else
    Field<s32>(roomActorsAlias, 0x8C) = 0;
    Field<s8>(gRuntimeState, 0x576) = 0;
#endif
}
}
