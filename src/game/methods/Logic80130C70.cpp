#include "game/Field.h"
#include "game/OrderCatalog.h"
#include "game/Rucksack.h"
#include "game/Singleton.h"
#include "game/Storage.h"

namespace FarmOrders {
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

extern "C" {
extern void* gMessageBank;
s32 CountLivestockByKind(void*, s32);
s32 CountBirdsBySpecies(void*, s32);
Animal* GetCowRecordByIndex(void*, s32);
Animal* FindCowRecordById(void*, s32);
bool IsCowPregnant(Animal*);
bool HasCowRecentlyCalved(Animal*);
u32 GetCowPregnancyDays(Animal*);
bool IsCalfKind(s32);
bool IsYoungCattleKind(s32);
u8 IsOrderAnimalFemale(s32);
s32 CheckBarnOrderCapacity(s32);
s32 GetBreedingFeeQuote(u32);
const u8* GetMessageText(void*, u32, u32);

s32 GetPoultryVariantFromOrderKind(s32 animalKind) {
    return animalKind - FirstPoultry;
}

u8 IsFacilityOwnedOrUnderConstruction(s32 facility) {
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
    void* records = Save::Instance()->Records();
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
    void* records = Save::Instance()->Records();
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
    void* records = Save::Instance()->Records();
    count += CountLivestockByKind(records, 1);
    count += CountLivestockByKind(records, 24);
    count += CountBirdsBySpecies(records, 0);
    count += CountBirdsBySpecies(records, 3);
    return count > 0 ? 1 : 0;
}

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
}
} // namespace FarmOrders
