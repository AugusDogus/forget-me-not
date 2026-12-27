#include "game/Field.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/OrderManager.h"
#include "game/SaveGame.h"

extern "C" {
void TryQueueHorseDelivery(void*);

s32 StagePendingAnimalOrders(PendingOrder* self) {
    const OrderList::Data& orders = ActiveFarmOrder().orders.data;
    if (!self->count) {
        if (orders.purchase != OrderList::NoKind) {
            gSaveGame->eventFlags.story.Set(0x36);
            self->kind = orders.purchase;
        }
        if (orders.service.slot != -1) {
            gSaveGame->eventFlags.story.Set(0x38);
            for (u32 i = 0; i < sizeof(self->details.name); ++i) {
                self->details.name[i] = orders.service.name.text[i];
            }
            self->details.otherKind = orders.service.kind;
            self->details.first = orders.service.slot;
            self->details.second = orders.service.partner;
        }
        TryQueueHorseDelivery(self);
    }
    self->count = 1;
    return 0;
}
}
#else
struct OrderName {
    u8 bytes[15];
};

extern "C" {
extern u8* gSaveGame;
u8* GetActiveFarmOrder(void*);
void TryQueueHorseDelivery(void*);

s32 StagePendingAnimalOrders(u8* self) {
    u8* pending = GetActiveFarmOrder(gSaveGame + 0x11B58);
    if (!self[0x1B]) {
        if (pending[0x2F2] != 0x1F) {
            Field<PriorityMask>(gSaveGame, 0x1207C)[0x36].Set();
            self[8] = pending[0x2F2];
        }
        if (Field<s8>(pending, 0x2F0) != -1) {
            Field<PriorityMask>(gSaveGame, 0x1207C)[0x38].Set();
            u8* entry = pending + 0x2E0;
            Field<OrderName>(self, 9) = Field<OrderName>(entry, 0);
            self[0x18] = entry[0xF];
            self[0x19] = entry[0x10];
            self[0x1A] = entry[0x11];
        }
        TryQueueHorseDelivery(self);
    }
    self[0x1B] = 1;
    return 0;
}
}
#endif
