#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp1/StorageWindow.h"

u32 RefrigeratorPage::Capacity() { return gSaveGame->refrigerator.Capacity(); }
u32 RefrigeratorPage::PageCount() { return (Capacity() + 9) / 10; }

u32 FoodStockPage::Capacity() { return gSaveGame->foodStock.Capacity(); }
u32 FoodStockPage::PageCount() { return (Capacity() + 9) / 10; }

u32 ShelfPage::Capacity() { return gSaveGame->shelf.Capacity(); }
u32 ShelfPage::PageCount() { return (Capacity() + 9) / 10; }
#else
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
#endif
