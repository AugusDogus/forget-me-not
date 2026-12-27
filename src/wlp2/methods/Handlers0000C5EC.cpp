#include "game/Field.h"

extern "C" {
s32 EnterHybridPlantState(void*, s32);
u8 IsHybridMessageWindowIdle();
s32 BeginHybridCropInspection(void*, void*);
extern u8* gDialogTask;

s32 HandleHybridHeldItemChoice(u8* self) {
    s32 value;

    if (IsHybridMessageWindowIdle() != 0) {
        if (Field<s32>(self, 0xE0) == 1) {
            value = Field<s32>(gDialogTask, 0x1C0);
            switch (value) {
            default:
            case 1:
                EnterHybridPlantState(self, 8);
                break;
            case 0:
                BeginHybridCropInspection(self, self + 0x124);
                break;
            }
        } else {
            EnterHybridPlantState(self, 8);
        }
    }
    return 0;
}
}
