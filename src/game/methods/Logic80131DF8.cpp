#include "game/FarmOrders.h"
#include "game/Memory.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"

extern "C" {
u32 CountLivestockByKind(AnimalData*, s32);
AnimalRecord* GetCowRecordByIndex(AnimalData*, u32);
s32 IsCowPregnant(Livestock*);
u32 GetCowPregnancyDays(const Livestock*);
bool IsLivestockOrderKind(s32);

s32 CheckBarnOrderCapacity(s32 excluded) {
    const OrderList::Data& orders = gSaveGame->statement.orders.data;
    AnimalData* records = &gSaveGame->animals;
    u32 used = CountLivestock(records);
    if (orders.purchase != OrderList::NoKind && IsLivestockOrderKind(orders.purchase)) ++used;
    if (orders.service.slot != -1) ++used;
    if (used >= 8) return 1;
    u32 count = CountLivestockByKind(records, 1);
    for (u32 i = 0; i < count; ++i) {
        Livestock* cow = static_cast<Livestock*>(GetCowRecordByIndex(records, i));
        if (cow && cow->id != excluded && IsCowPregnant(cow) &&
            (cow->orderedPregnancy || GetCowPregnancyDays(cow) > 2)) ++used;
    }
    return used >= 8 ? 2 : 0;
}
}
#else
extern "C" {
extern u8* gSaveGame;
s32 CountLivestock(void*);
s32 CountLivestockByKind(void*, s32);
void* GetCowRecordByIndex(void*, s32);
bool IsCowPregnant(void*);
u32 GetCowPregnancyDays(void*);
bool IsLivestockOrderKind(s32);

s32 CheckBarnOrderCapacity(s32 excluded) {
    u8* orders = gSaveGame + 0x11508;
    u8* records = &Field<u8>(gSaveGame, 0x27E60);
    void* animal;
    s32 i;
    s32 used = CountLivestock(records);
    u8 kind = orders[0x2E];
    if (kind != 0x1F && IsLivestockOrderKind(kind)) {
        ++used;
    }
    if (Field<s8>(orders, 0x2C) != -1) {
        ++used;
    }
    if (8 - used <= 0) {
        return 1;
    }
    s32 total = CountLivestockByKind(records, 1);
    for (i = 0; i < total; ++i) {
        animal = GetCowRecordByIndex(records, i);
        if (excluded != Field<s32>(animal, 8) && IsCowPregnant(animal)) {
            u32 days = GetCowPregnancyDays(animal);
            if (Field<u8>(animal, 0x178) || days > 2) {
                ++used;
            }
        }
    }
    return 0 >= 8 - used ? 2 : 0;
}
}

#endif

extern "C" void UnsetGameTime(GameTime*);
extern "C" void* memset(void*, int, size_t);

inline void AnimalOrders::Data::ClearPending() {
    GameTime time;
    UnsetGameTime(&time);
    memset(name, 0, sizeof(name));
    id = -1;
    date = time.ticks;
}

inline void AnimalOrders::Data::ClearPair() {
    GameTime time;
    UnsetGameTime(&time);
    memset(firstName, 0, sizeof(firstName));
    memset(secondName, 0, sizeof(secondName));
    first = -1;
    second = -1;
    secondDate = time.ticks;
    count = 0;
    kind = 0;
}

inline void AnimalOrders::Data::ClearSales() {
    GameTime time;
    UnsetGameTime(&time);
    for (int i = 0; i < 3; ++i) {
        ids[i] = 0;
    }
    lastDate = time.ticks;
}

AnimalOrders::AnimalOrders() {
#ifdef AWL_HOST
    // Names and delivery dates share one padded record on the card.
    memset(&data, 0, sizeof(data));
#endif
    data.ClearPending();
    data.ClearPair();
    data.ClearSales();
    data.flags = 0;
}

AnimalOrders::~AnimalOrders() {}
