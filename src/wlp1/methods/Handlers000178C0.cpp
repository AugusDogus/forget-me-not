#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp1/ShopMenu.h"

extern "C" {
void InitializeShopMenuLayout(ShopMenu*);
void ShowDailyRegisterTab(ShopMenu*);

void InitializeShopMenu(ShopMenu* self) {
    InitializeShopMenuLayout(self);
    ShowDailyRegisterTab(self);
    if (gSaveGame->animalOrders.data.flags) {
        self->Queue(0, 0, 0);
    }
}
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void InitializeShopMenuLayout(void*);
void ShowDailyRegisterTab(void*);
extern u8* gSaveGame;

u8* InitializeShopMenu(u8* self) {
    u8* value;
    u8** value2;

    InitializeShopMenuLayout(self);
    ShowDailyRegisterTab(self);
    value = gSaveGame + 0x10000;
    if (Field<u32>(gSaveGame, 0x11AFC) != 0U) {
        value2 = Field<u8**>(self, 0x4C);
        value =
            (u8*)reinterpret_cast<Method3<0x0, 0xc, u8*, s32, s32, s32>*>(value2)->Invoke(0, 0, 0);
    }
    return value;
}
}
#endif
