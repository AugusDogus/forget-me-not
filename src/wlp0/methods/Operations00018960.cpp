#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp0/states/MiniStates8037A77C.h"
#endif

extern "C" {
void TryOpenMinigameDialogue(s32, s32);
extern const u8 lbl_1_rodata_6D8[] = {26, 27, 28, 29, 30, 31, 32, 33, 34};

#ifdef AWL_HOST
void OpenBoardTutorialDialogue(BoardTutorial* self) {
    TryOpenMinigameDialogue(lbl_1_rodata_6D8[self->dialogue], self->playerFirst ? 0x17 : 0x16);
}
}
#else
void OpenBoardTutorialDialogue(void* self) {
    if (Field<u8>(self, 0x61) != 0) {
        TryOpenMinigameDialogue(*(lbl_1_rodata_6D8 + Field<s32>(self, 0x54)), 0x17);
        return;
    }
    TryOpenMinigameDialogue(*(lbl_1_rodata_6D8 + Field<s32>(self, 0x54)), 0x16);
}
}
#endif
