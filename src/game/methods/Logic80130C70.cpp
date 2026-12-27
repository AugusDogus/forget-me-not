#include "game/Field.h"
#include "game/OrderCatalog.h"
#include "game/Rucksack.h"
#include "game/Singleton.h"
#include "game/Storage.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"
#endif

namespace FarmOrders {
#ifdef AWL_HOST
typedef AnimalRecord Animal;
#else
struct Order {
    u8 fields[0x1B];
    s8 sale;
    u8 name[15];
    u8 field2B;
    s8 animal;
    s8 partner;
    u8 animalKind;
    s16 supplies[3];
    u16 toolFlags;
    u16 facilities;
};

struct Balance {
    s32 field00;
    s32 money;
};

struct Animal {
    s32 kind;
    s32 subtype;
    s32 id;
    u8 fields[0x20 - 0xC];
    virtual bool Unavailable();
    u8 fields24[0x178 - 0x24];
    u8 flag178;
};

#endif

struct Formatter {
    Formatter();

    virtual ~Formatter() {}

    const u8* text[8];
    s32 numbers[8];
    s32 options[8];
    u32 flags;
    u32 Length(const u8* format);
    u8* Write(u8* data, const u8* format);
};

struct MessageBuffer {
    void Resize(u32 size);
    u8* Data();
};

#ifndef AWL_HOST
struct Save;
extern "C" Save* gSaveGame;

struct Save : Singleton<Save, &gSaveGame> {
    void* Records() {
        return &Field<u8>(this, 0x27E60);
    }

    Order* Orders() {
        return &Field<Order>(this, 0x11508);
    }
};

#endif

extern "C" {
extern void* gMessageBank;
#ifdef AWL_HOST
u32 CountLivestockByKind(AnimalData*, s32);
u32 CountBirdsBySpecies(AnimalData*, s32);
AnimalRecord* GetCowRecordByIndex(AnimalData*, u32);
AnimalRecord* FindCowRecordById(AnimalData*, s32);
s32 IsCowPregnant(Livestock*);
u8 HasCowRecentlyCalved(Livestock*);
u32 GetCowPregnancyDays(const Livestock*);
s32 IsCalfKind(s32);
s32 IsYoungCattleKind(u32);
#else
s32 CountLivestockByKind(void*, s32);
s32 CountBirdsBySpecies(void*, s32);
Animal* GetCowRecordByIndex(void*, s32);
Animal* FindCowRecordById(void*, s32);
bool IsCowPregnant(Animal*);
bool HasCowRecentlyCalved(Animal*);
u32 GetCowPregnancyDays(Animal*);
bool IsCalfKind(s32);
bool IsYoungCattleKind(s32);
#endif
u8 IsOrderAnimalFemale(s32);
s32 CheckBarnOrderCapacity(s32);
s32 GetBreedingFeeQuote(u32);
const u8* GetMessageText(void*, u32, u32);

s32 GetPoultryVariantFromOrderKind(s32 animalKind) {
    return animalKind - FirstPoultry;
}

u8 IsFacilityOwnedOrUnderConstruction(s32 facility) {
#ifdef AWL_HOST
    if (facility == gSaveGame->upgradeOrder.state) return 1;
    switch (facility) {
    case 0: return gSaveGame->facility1;
    case 1: return gSaveGame->facility2;
    case 2: return gSaveGame->facility0;
    case 3: return gSaveGame->facility3;
    default: return 0;
    }
#else
    Save* save = Save::Instance();
    u8 owned = 0;
    switch (facility) {
    case 0:
        owned = Field<u8>(save, 0x299A5);
        break;
    case 1:
        owned = Field<u8>(save, 0x299A6);
        break;
    case 2:
        owned = Field<u8>(save, 0x299A4);
        break;
    case 3:
        owned = Field<u8>(save, 0x299A7);
        break;
    }
    if (facility == Field<s32>(save, 0x11A8C)) {
        owned = 1;
    }
    return owned;
#endif
}

MessageBuffer* FormatOrderAnimalNameBySex(MessageBuffer* output, const u8* name, s32 kind) {
    void* messages = gMessageBank;
    Formatter args;
    const u8* format;
    if (orderCatalog[kind].female) {
        format = GetMessageText(messages, 0x41, 0x26);
    } else {
        format = GetMessageText(messages, 0x41, 0x25);
    }
    args.text[0] = name;
    output->Resize(args.Length(format));
    args.Write(output->Data(), format);
    return output;
}

bool HasFemaleCattle() {
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = Save::Instance()->Records();
#endif
    s32 count = CountLivestockByKind(records, 1);
    for (s32 i = 0; i < count; ++i) {
        Animal* animal = GetCowRecordByIndex(records, i);
        if (animal && IsOrderAnimalFemale(animal->kind) && animal->id != -1) {
            return true;
        }
    }
    return false;
}

bool HasCattleBreedingPair() {
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = Save::Instance()->Records();
#endif
    s32 count = CountLivestockByKind(records, 1);
    s32 i;
    bool male, female;
    female = false;
    male = false;
    for (i = 0; i < count; ++i) {
        Animal* animal = GetCowRecordByIndex(records, i);
        if (animal) {
            if (IsOrderAnimalFemale(animal->kind)) {
                if (animal->id != -1) {
                    female = true;
                }
            } else if (animal->id != -1) {
                male = true;
            }
        }
    }
    if (male && female) {
        return true;
    }
    return false;
}

bool HasAnimalsForSale() {
    s32 count = 0;
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = Save::Instance()->Records();
#endif
    count += CountLivestockByKind(records, 1);
    count += CountLivestockByKind(records, 24);
    count += CountBirdsBySpecies(records, 0);
    count += CountBirdsBySpecies(records, 3);
    return count > 0 ? 1 : 0;
}

#ifdef AWL_HOST
s32 CheckCowBreedingOrder(const OrderList* order, const Money* balance, u8 ignorePrice) {
    AnimalData* records = &gSaveGame->animals;
    s32 id = order->data.service.slot;
    s32 pending = gSaveGame->statement.orders.data.service.slot;
    if (id == -1) return -1;
    if (pending != -1) return id == pending ? 10 : 11;
    if (CheckBarnOrderCapacity(-1)) return 1;
    u32 count = CountLivestockByKind(records, 1);
    for (u32 i = 0; i < count; ++i) {
        Livestock* other = static_cast<Livestock*>(GetCowRecordByIndex(records, i));
        if (other && other->id != id && IsCowPregnant(other)) {
            u32 days = GetCowPregnancyDays(other);
            if ((other->orderedPregnancy || days > 2) && days < 13) return 2;
        }
    }
    Livestock* animal = static_cast<Livestock*>(FindCowRecordById(records, id));
    if (!animal) return 11;
    if (!ignorePrice && GetBreedingFeeQuote(animal->kind) > balance->amount.value) return 3;
    if (IsCalfKind(animal->kind) || IsYoungCattleKind(animal->kind)) return 4;
    if (animal->Sick()) return 5;
    if (animal->orderedPregnancy) return 9;
    if (IsCowPregnant(animal) && GetCowPregnancyDays(animal) > 2) return 6;
    if (HasCowRecentlyCalved(animal)) return 7;
    return id == order->data.sale.slot ? 8 : 0;
}

s32 CheckBreedingPartner(const OrderList* order, u8) {
    s32 id = order->data.service.partner;
    if (id == -1) return 0;
    AnimalRecord* animal = FindCowRecordById(&gSaveGame->animals, id);
    if (!animal) return 11;
    if (IsCalfKind(animal->kind) || IsYoungCattleKind(animal->kind)) return 4;
    if (animal->Sick()) return 5;
    return id == order->data.sale.slot ? 8 : 0;
}

s32 CheckFarmToolOrder(s32 slot, const Money* balance, u8 ignorePrice) {
    s32 item = FarmToolId(slot);
    if ((1 << slot) & gSaveGame->statement.orders.data.tools) return 2;
    if (HasTool(item)) return 3;
    if (!ignorePrice && static_cast<u16>(itemTable[item].price) * 10 > balance->amount.value) return 4;
    return 0;
}
#else
s32 CheckCowBreedingOrder(const Order* order, const Balance* balance, u8 ignorePrice) {
    void* records = Save::Instance()->Records();
    Order* pending = Save::Instance()->Orders();
    if (order->animal == -1) {
        return -1;
    }
    if (pending->animal != -1) {
        return order->animal == pending->animal ? 10 : 11;
    }
    if (CheckBarnOrderCapacity(-1)) {
        return 1;
    }
    Animal* animal;
    s32 count = CountLivestockByKind(records, 1);
    Animal* other;
    for (s32 i = 0; i < count; ++i) {
        other = GetCowRecordByIndex(records, i);
        if (order->animal != other->id && IsCowPregnant(other)) {
            u32 days = GetCowPregnancyDays(other);
            if (!other->flag178) {
                if (days > 2 && days < 13) {
                    return 2;
                }
            } else if (days < 13) {
                return 2;
            }
        }
    }
    animal = FindCowRecordById(records, order->animal);
    s32 kind = animal->kind;
    if (!ignorePrice && GetBreedingFeeQuote(kind) > balance->money) {
        return 3;
    }
    if (IsCalfKind(animal->kind) || IsYoungCattleKind(animal->kind)) {
        return 4;
    }
    if (animal->Unavailable()) {
        return 5;
    }
    if (animal->flag178) {
        return 9;
    }
    if (IsCowPregnant(animal) && GetCowPregnancyDays(animal) > 2) {
        return 6;
    }
    if (HasCowRecentlyCalved(animal)) {
        return 7;
    }
    return order->animal == order->sale ? 8 : 0;
}

s32 CheckBreedingPartner(const Order* order, u8) {
    void* records = Save::Instance()->Records();
    if (order->partner == -1) {
        return 0;
    }
    Animal* animal = FindCowRecordById(records, order->partner);
    if (IsCalfKind(animal->kind) || IsYoungCattleKind(animal->kind)) {
        return 4;
    }
    if (animal->Unavailable()) {
        return 5;
    }
    return order->partner == order->sale ? 8 : 0;
}

s32 CheckFarmToolOrder(s32 slot, const Balance* balance, u8 ignorePrice) {
    Order* orders = Save::Instance()->Orders();
    s32 item = FarmToolId(slot);
    if ((1 << slot) & orders->toolFlags) {
        return 2;
    }
    if (HasTool(item)) {
        return 3;
    }
    if (!ignorePrice && Field<u16>(&itemTable[item], 0xC) * 10 > balance->money) {
        return 4;
    }
    return 0;
}
#endif
}
} // namespace FarmOrders
