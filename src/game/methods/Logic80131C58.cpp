#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"

extern "C" {
AnimalRecord* FindCowRecordById(AnimalData*, s32);
s32 IsCowPregnant(Livestock*);
bool IsCattleOrderKind(s32);
u8 IsOrderAnimalFemale(s32);

s32 CheckAnimalSaleOrder(const OrderList* self) {
    const OrderList::Data& order = self->data;
    s32 id = order.sale.slot;
    if (id == -1) return 1;
    AnimalData* animals = &gSaveGame->animals;
    const AnimalRecord* animal = FindAnimalRecord(animals, id);
    if (!animal) return 1;
    if (animal->Sick()) return 2;
    const OrderList::Data& pending = gSaveGame->statement.orders.data;
    if (pending.sale.slot == id) return 8;
    if (IsCattleOrderKind(order.sale.kind)) {
        Livestock* cow = static_cast<Livestock*>(FindCowRecordById(animals, id));
        if (!cow) return 1;
        if (IsOrderAnimalFemale(order.sale.kind)) {
            if (cow->orderedPregnancy) return cow->notified ? 4 : 7;
            if (IsCowPregnant(cow)) return 3;
            if (order.service.slot == id) return 5;
            if (pending.service.slot == id) return 6;
        } else {
            if (order.service.partner == id) return 5;
            if (pending.service.partner == id) return 6;
        }
    }
    return 0;
}
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
extern u8* gSaveGame;
Method0<0x20, 8, bool>* FindAnimalRecord(void*, s32);
void* FindCowRecordById(void*, s32);
bool IsCowPregnant(void*);
bool IsCattleOrderKind(s32);
u8 IsOrderAnimalFemale(s32);

s32 CheckAnimalSaleOrder(const void* self) {
    s32 id;
    u8* orders = gSaveGame + 0x11508;
    u8* records = gSaveGame + 0x27E60;
    if (Field<s8>(self, 0x1B) == -1) {
        return 1;
    }
    id = Field<s8>(self, 0x1B);
    if (FindAnimalRecord(records, id)->Invoke()) {
        return 2;
    }
    s32 pending = Field<s8>(orders, 0x1B);
    if (pending != -1 && id == pending) {
        return 8;
    }
    void* animal;
    s32 kind = Field<u8>(self, 0x1A);
    if (IsCattleOrderKind(kind)) {
        animal = FindCowRecordById(records, id);
        if (IsOrderAnimalFemale(kind)) {
            if (IsCowPregnant(animal)) {
                if (Field<u8>(animal, 0x178)) {
                    return Field<u8>(animal, 0x19F) ? 4 : 7;
                }
                return 3;
            }
            if (Field<u8>(animal, 0x178)) {
                return Field<u8>(animal, 0x19F) ? 4 : 7;
            }
            if (id == Field<s8>(self, 0x2C)) {
                return 5;
            }
            if (id == Field<s8>(orders, 0x2C)) {
                return 6;
            }
        } else {
            if (id == Field<s8>(self, 0x2D)) {
                return 5;
            }
            if (id == Field<s8>(orders, 0x2D)) {
                return 6;
            }
        }
    }
    return 0;
}
}
#endif
