#include "game/Field.h"

extern "C" {
void TryOpenMinigameDialogue(s32, s32);
extern const u8 lbl_1_rodata_6D8[] = {26, 27, 28, 29, 30, 31, 32, 33, 34};

void OpenBoardTutorialDialogue(void* self) {
    if (Field<u8>(self, 0x61) != 0) {
        TryOpenMinigameDialogue(*(lbl_1_rodata_6D8 + Field<s32>(self, 0x54)), 0x17);
        return;
    }
    TryOpenMinigameDialogue(*(lbl_1_rodata_6D8 + Field<s32>(self, 0x54)), 0x16);
}
}
