#include "game/Barn.h"
#include "game/Field.h"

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
