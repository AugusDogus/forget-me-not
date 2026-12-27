#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/CookingMenu.h"
#endif

extern "C" {
void ChangeRucksackItem(s32, s32, s32, s32);
#ifdef AWL_HOST
MenuIcon* SetMenuIconOverlayVisible(MenuIcon*, bool);

void BeginThirdCookingIngredient(CookingMenu* self) {
    for (int i = 0; i < 3; ++i) {
        SetMenuIconOverlayVisible(&self->ingredients[i], false);
    }
    MenuIcon& third = self->ingredients[2];
    if (third.item != NoItem && (itemTable[third.item].flags & 0x10)) {
        self->bag->Change(third.item, 1);
    }
    SetMenuIconOverlayVisible(&third, true);
    SetMenuIconItem(&third, NoItem);
}
#else
void SetMenuIconItem(void*, s32);
void SetMenuIconOverlayVisible(void*, s32);
extern u8 itemTableBytes[];

void BeginThirdCookingIngredient(u8* self) {
    s32 value;
    s32 value3;
    s32 value2;

    value2 = 0;
    value3 = 0;
    do {
        SetMenuIconOverlayVisible((self + 0x57E8) + value3, 0);
        value2 += 1;
        value3 += 0x250;
    } while (value2 < 3);
    value = Field<s32>(self, 0x5E70);
    if ((value != 0) && (Field<s32>((itemTableBytes + (value * 0x24)), 0x1C) & 0x10)) {
        ChangeRucksackItem(Field<s32>(self, 0x547C), value, 1, -1);
    }
    SetMenuIconOverlayVisible(self + 0x5C88, 1);
    SetMenuIconItem(self + 0x5C88, 0);
}
#endif

void BeginSecondBreedingInput(u8* self) {
    s32 value;
    s32 value3;
    s32 value2;

    value2 = 0;
    value3 = 0;
    do {
#ifdef AWL_HOST
        SetMenuIconOverlayVisible(&Field<MenuIcon>(self, 0x54B4 + value3), false);
#else
        SetMenuIconOverlayVisible((self + 0x54B4) + value3, 0);
#endif
        value2 += 1;
        value3 += 0x250;
    } while (value2 < 2);
    value = Field<s32>(self, 0x58EC);
    if (value != 0) {
        ChangeRucksackItem(Field<s32>(self, 0x547C), value, 1, -1);
    }
#ifdef AWL_HOST
    MenuIcon& second = Field<MenuIcon>(self, 0x5704);
    SetMenuIconItem(&second, NoItem);
    SetMenuIconOverlayVisible(&second, true);
#else
    SetMenuIconItem(self + 0x5704, 0);
    SetMenuIconOverlayVisible(self + 0x5704, 1);
#endif
}
}
