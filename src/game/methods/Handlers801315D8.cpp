#include "game/Field.h"
#include "game/Task.h"

struct LeafManager : Task {
    Task* effect;
};

extern "C" {
s32 GetAnimalPurchasePrice(s32);
u8 IsLivestockOrderKind(s32);
s32 CheckBarnOrderCapacity(s32);
s32 CheckCoopOrderCapacity(s32*);

s32 CheckAnimalPurchaseOrder(void* order, void* account, u8 skipPayment) {
    u8 kind = Field<u8>(order, 0x2E);
    if (kind == 0x1F) {
        return -1;
    }
    if (IsLivestockOrderKind(kind)) {
        s32 barnStatus = CheckBarnOrderCapacity(-1);
        if (barnStatus != 0) {
            return barnStatus;
        }
        if (!skipPayment && GetAnimalPurchasePrice(Field<u8>(order, 0x2E)) > Field<s32>(account, 4)) {
            return 3;
        }
    } else {
        s32 used;
        s32 coopStatus = CheckCoopOrderCapacity(&used);
        if (coopStatus != 0) {
            return coopStatus;
        }
        if (!skipPayment && GetAnimalPurchasePrice(Field<u8>(order, 0x2E)) > Field<s32>(account, 4)) {
            return 6;
        }
    }
    return 0;
}

s32 BeginLeafManagerUpdate(LeafManager* self, u32 events) {
    return self->effect->BeginUpdate(events);
}
}
