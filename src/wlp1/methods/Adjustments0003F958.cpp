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
