#include "game/Field.h"
#include "wlp2/states/RoomStates803F907C.h"

struct DialogTask;

extern "C" {
s32 EnterHybridPlantState(RoomStates803F907C*, s32);
u8 IsHybridMessageWindowIdle();
extern DialogTask* gDialogTask;

s32 HandleHybridCrossingRepeatChoice(RoomStates803F907C* plant, StateEvent*) {
    if (IsHybridMessageWindowIdle() != 0) {
        s32 choice = Field<s32>(gDialogTask, 0x1C0);
        switch (choice) {
        default:
        case 1:
            EnterHybridPlantState(plant, 9);
            break;
        case 0:
            EnterHybridPlantState(plant, 10);
            break;
        }
    }
    return 0;
}

s32 HandleHybridInspectionRepeatChoice(RoomStates803F907C* plant, StateEvent*) {
    if (IsHybridMessageWindowIdle() != 0) {
        s32 choice = Field<s32>(gDialogTask, 0x1C0);
        switch (choice) {
        default:
        case 1:
            EnterHybridPlantState(plant, 9);
            break;
        case 0:
            EnterHybridPlantState(plant, 21);
            break;
        }
    }
    return 0;
}
}
