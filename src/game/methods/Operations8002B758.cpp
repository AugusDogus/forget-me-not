#include "game/Field.h"

extern "C" {
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
void DestroyCharacterArchiveSlot(void*, s32);
extern u8 characterModelData[];

void DestroyCharacterArchiveSlots() {
    __destroy_arr(characterModelData, &DestroyCharacterArchiveSlot, 0x44, 0x4C);
}
}
