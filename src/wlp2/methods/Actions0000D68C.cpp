#include "game/Field.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/DialoguePrompt.h"
#endif

extern "C" {
#ifdef AWL_HOST
extern void* gDialogTask;
#else
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 gDialogTask;
extern void* gClockAlias;
#endif

s32 PromptAnotherHybridCrossing() {
#ifdef AWL_HOST
    gClock->running = false;
#else
    Field<s8>(gClockAlias, 8) = 0;
#endif
    return TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x41, -1, 0x70, 0, 0);
}

s32 PromptAnotherHybridInspection() {
#ifdef AWL_HOST
    gClock->running = false;
#else
    Field<s8>(gClockAlias, 8) = 0;
#endif
    return TryOpenDialogueWindow(gDialogTask, 0, 0x24, 0x42, -1, 0x70, 0, 0);
}
}
