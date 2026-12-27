#include "dolphin/types.h"

struct RoomCharacter;

extern "C" {
void SetTimedRoomCharacterState(RoomCharacter*, s32);
u32 NextRandomWord();
extern u32 lbl_3_data_7B78;

void ChooseRoomCharacterIdleState(RoomCharacter* self) {
    u32 roll = NextRandomWord() % (lbl_3_data_7B78 + 1);
    s32 state;
    if (roll < 35) {
        state = 0;
    } else if (roll < 60) {
        state = 6;
    } else if (roll < 80) {
        state = 7;
    } else if (roll < 90) {
        state = 8;
    } else {
        state = 5;
    }
    SetTimedRoomCharacterState(self, state);
}
}
