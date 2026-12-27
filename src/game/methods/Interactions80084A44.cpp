#include "game/Field.h"

#ifdef AWL_HOST
#include "game/Shortcut.h"

extern "C" void ClearMenuIcon(MenuIcon*);

extern "C" void CloseShortcutMenu(Shortcut* menu) {
    menu->active = 0;
    ClearTextBuffer(&menu->itemName.text);
    ClearTextBuffer(&menu->categoryName.text);
    for (s32 i = 0; i < 3; ++i) ClearMenuIcon(&menu->items[i]);
}
#else
extern "C" {
void ClearMenuIcon(void*);
void ClearTextBuffer(void*);

void CloseShortcutMenu(u8* self) {
    s32 value2;
    s32 value;

    Field<s8>(self, 0xECC) = 0;
    ClearTextBuffer(self + 0x58C);
    ClearTextBuffer(self + 0x4F4);
    value = 0;
    value2 = 0;
    do {
        ClearMenuIcon((self + 0x754) + value2);
        value += 1;
        value2 += 0x250;
    } while (value < 3);
}
}
#endif
