#include "game/Field.h"

extern "C" {
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 gDialogTask;
extern void* gClockAlias;

s32 PromptAnotherHybridCrossing() {
    Field<s8>(gClockAlias, 8) = 0;
    return TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x41, -1, 0x70, 0, 0);
}

s32 PromptAnotherHybridInspection() {
    Field<s8>(gClockAlias, 8) = 0;
    return TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x42, -1, 0x70, 0, 0);
}
}
