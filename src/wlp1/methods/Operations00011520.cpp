#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
extern s32 gSaveGame;

s32 GetRefrigeratorCapacity() {

    return reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x1480))->Invoke();
}

u32 GetRefrigeratorPageCount() {

    return (u32)(reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x1480))->Invoke() +
                 9) /
           (u32)10U;
}

s32 GetFoodStockCapacity() {

    return reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x14A8))->Invoke();
}

u32 GetFoodStockPageCount() {

    return (u32)(reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x14A8))->Invoke() +
                 9) /
           (u32)10U;
}

s32 GetStoreShelfCapacity() {

    return reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x14D0))->Invoke();
}

u32 GetStoreShelfPageCount() {

    return (u32)(reinterpret_cast<Method0<0x4, 0x40, s32>*>((gSaveGame + 0x14D0))->Invoke() +
                 9) /
           (u32)10U;
}
}
