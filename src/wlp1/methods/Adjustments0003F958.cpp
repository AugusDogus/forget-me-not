#ifdef AWL_HOST
#include "game/Task.h"

extern "C" void ConfigureDreamBeginFrameBlocks() {
    gTasks->blocked.Clear();
    gTasks->Block(0x1000);
    for (u32 group = 0x4000; group <= 0xD000; group += 0x1000) {
        gTasks->Block(group);
    }
}

extern "C" void ConfigureDreamEndFrameBlocks() {
    gTasks->blocked.Clear();
    const u32 priorities[] = {1, 0x2000, 0x3000, 0x5000, 0xE000, 0xE001, 0x10000};
    for (u32 priority : priorities) {
        gTasks->Block(priority);
    }
}
#else
#include "game/Field.h"

extern "C" {
void BlockTaskPriorityGroup(s32, s32);
void ClearPackedArray(s32);
extern s32 gTasksAlias;

void ConfigureDreamBeginFrameBlocks() {
    s32 value;

    value = gTasksAlias;
    ClearPackedArray(value + 0x2C);
    BlockTaskPriorityGroup(value, 0x1000);
    BlockTaskPriorityGroup(value, 0x4000);
    BlockTaskPriorityGroup(value, 0x5000);
    BlockTaskPriorityGroup(value, 0x6000);
    BlockTaskPriorityGroup(value, 0x7000);
    BlockTaskPriorityGroup(value, 0x8000);
    BlockTaskPriorityGroup(value, 0x9000);
    BlockTaskPriorityGroup(value, 0xA000);
    BlockTaskPriorityGroup(value, 0xB000);
    BlockTaskPriorityGroup(value, 0xC000);
    BlockTaskPriorityGroup(value, 0xD000);
}

void ConfigureDreamEndFrameBlocks() {
    s32 value;

    value = gTasksAlias;
    ClearPackedArray(value + 0x2C);
    BlockTaskPriorityGroup(value, 1);
    BlockTaskPriorityGroup(value, 0x2000);
    BlockTaskPriorityGroup(value, 0x3000);
    BlockTaskPriorityGroup(value, 0x5000);
    BlockTaskPriorityGroup(value, 0xE000);
    BlockTaskPriorityGroup(value, 0xE001);
    BlockTaskPriorityGroup(value, 0x10000);
}
}
#endif
