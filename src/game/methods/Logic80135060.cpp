#include "game/AnimalEvent.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Storage.h"

extern "C" {
extern void* gAnimalActors;
extern u8* gSaveGame;
s32 FindCalfId(void*);
s32 GetActorIdForAnimal(void*, s32);

void SendAnimalSaleEvent(void*, s32 id) {
    if (id != -1) {
        if (id == FindCalfId(gSaveGame + 0x27E60)) {
            gSaveGame[0x299AF] = 0;
            gSaveGame[0x299B0] = 0;
        }
        AnimalEvent event(0x7B5, 0x28, NULL, GetActorIdForAnimal(gAnimalActors, id), 0, origin, 0.0f);
        SendActorMessage(&event);
    }
}
}

struct PendingStock {
    u8 prefix[4];
    Stock stock;
};

struct OrderFlagData {
    u8 prefix[0x207C];
    PackedArray flags;
};

extern "C" {
extern u8* gRuntimeState;
extern void* gEventManager;

static inline u8* ActiveOrder() {
    OrderFlagData* save = reinterpret_cast<OrderFlagData*>(gSaveGame + 0x10000);
    if (Field<s32>(gEventManager, 0x4574) != 2 && !save->flags.Get(0x37) && !save->flags.Get(0x39)) {
        return gRuntimeState + 0x6C;
    }
    return gSaveGame + 0x11568;
}

bool HasAnimalSupplyOrders(void*);

bool HasShipmentStock(void*) {
    PendingStock* order = reinterpret_cast<PendingStock*>(ActiveOrder());
    bool crops = order->stock.HasCrops();
    bool products = order->stock.HasProducts();
    return products | crops;
}

bool HasPendingAnimalPurchase(void*) {
    return ActiveOrder()[0x2F2] != 0x1F;
}

bool HasPendingBreedingOrder(void*) {
    return Field<s8>(ActiveOrder(), 0x2F0) != -1;
}

bool HasPendingSupplyOrToolOrder(void*) {
    u8* order = ActiveOrder();
    return HasAnimalSupplyOrders(order + 0x2C4) | (Field<u16>(order, 0x2FA) != 0);
}

bool HasPendingFacilityOrder(void*) {
    return Field<u16>(ActiveOrder(), 0x2FC) != 0;
}
}
