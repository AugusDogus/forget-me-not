#include "game/FarmOrders.h"
#include "game/Field.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

#ifdef AWL_HOST
UpgradeOrder::UpgradeOrder() : state(5), count(0), active(false) {}
#else
UpgradeOrder::UpgradeOrder() : state(5), count(0) {}
#endif

UpgradeOrder::~UpgradeOrder() {}

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

bool TickFacilityUpgrade(UpgradeOrder* self) {
    if (self->state != 5) {
        if (!self->active) {
            --self->count;
            if (self->count <= 0) {
#ifndef AWL_HOST
                u8* save = gSaveGame + 0x10000;
#endif
                s32 index = -1;
                switch (self->state) {
                case 0:
                    index = 0;
                    break;
                case 1:
                    index = 1;
                    break;
                case 2:
                    index = 3;
                    break;
                case 3:
                    index = 2;
                    break;
                }
                if (index != -1) {
#ifdef AWL_HOST
                    gSaveGame->eventFlags.story.Set(index);
#else
                    Field<PriorityMask>(save, 0x207C)[index].Set();
#endif
                    self->active = true;
                }
                return true;
            }
        }
        return false;
    }
    return false;
}
}

struct UpgradeFlags {
    u8 prefix[0x207C];
    PriorityMask flags;
};

#ifdef __MWERKS__
#pragma push
#pragma optimization_level 1
#endif

extern "C" void QueueFacilityUpgradeEvent(UpgradeOrder* self) {
    UpgradeOrder* const order = self;
#ifndef AWL_HOST
    u8* save = gSaveGame;
    save += 0x10000;
#endif
    s32 index = -1;
    switch (self->state) {
    case 0: index = 0x44; break;
    case 1: index = 0x45; break;
    case 2: index = 0x47; break;
    case 3: index = 0x46; break;
    }
    if (index != -1) {
#ifdef AWL_HOST
        gSaveGame->eventFlags.story.Set(index);
#else
        reinterpret_cast<UpgradeFlags*>(save)->flags[index].Set();
#endif
        order->active = true;
    }
}

#ifdef __MWERKS__
#pragma pop
#endif

extern "C" s32 GetOrderNoticeAnimalId(const AnimalOrders* self, s32 index) {
    s32 id = -1;
    u32 flags = self->data.flags;
    if (flags & (1u << index)) {
        switch (index) {
        case 0:
        case 1:
            id = self->data.id;
            break;
        case 2:
        case 3:
            if (self->data.kind == 1) {
                id = self->data.first;
            } else {
                id = self->data.second;
            }
            break;
        }
    }
    return id;
}

PendingOrder::PendingOrder() {
    ResetPendingAnimalOrder(this);
}

PendingOrder::~PendingOrder() {}
