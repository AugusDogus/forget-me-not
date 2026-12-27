#include "game/Field.h"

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
