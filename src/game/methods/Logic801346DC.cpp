#include "game/Barn.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/OrderManager.h"
#include "game/SaveGame.h"

extern "C" {
void SendAnimalSaleEvent(void*, s32);
}

bool OrderManager::ReassignStall(s32 reservation, s32 animal) {
    FeedBarn& barn = gSaveGame->barn;
    const s32 slot = barn.Find(reservation);
    if (slot == -1) return false;
    barn.Assign(slot, animal);
    return true;
}

extern "C" bool ProcessOrderedAnimalSale(OrderManager* self) {
    Sale& sale = gSaveGame->statement.orders.data.sale;
    if (sale.slot != -1) {
        SendAnimalSaleEvent(self, sale.slot);
        sale.slot = -1;
    }
    self->ReassignStall(0x42, 0x43);
    return true;
}
#else
struct AnimalOrder {
    u8 prefix[0x13];
    s8 id;
};

extern "C" {
extern u8* gSaveGame;
void SendAnimalSaleEvent(void*, s32);

bool ProcessOrderedAnimalSale(void* self) {
    Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
    u8* order = gSaveGame + 0x11508;
    if (Field<s8>(order, 0x1B) != -1) {
        AnimalOrder& record = Field<AnimalOrder>(order, 8);
        SendAnimalSaleEvent(self, record.id);
        record.id = -1;
    }
    u32 slot = barn.Find(0x42);
    if (slot != 0xFFFFFFFF) {
        barn.Remove(0x42);
        barn.Assign(slot, 0x43);
    }
    return true;
}
}
#endif
