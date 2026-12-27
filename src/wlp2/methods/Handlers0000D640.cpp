#include "wlp2/states/RoomStates803F907C.h"

extern "C" {
s32 EnterHybridPlantState(RoomStates803F907C*, s32);
u8 IsHybridMessageWindowIdle();

s32 FinishHybridRucksackFullMessage(RoomStates803F907C* self) {
    if (IsHybridMessageWindowIdle()) {
        EnterHybridPlantState(self, 0x14);
    }
    return 0;
}

s32 FinishHybridInspectionRejection(RoomStates803F907C* self) {
    if (IsHybridMessageWindowIdle()) {
        EnterHybridPlantState(self, 0x1A);
    }
    return 0;
}
}
