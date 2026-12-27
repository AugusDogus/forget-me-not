#include "game/Task.h"

struct DrawPass {
    u8 state[0xC];
    DrawTask task;
};

extern DrawPass gDrawPasses[6];

void QueueDrawPasses() {
    DrawPass* const passes = gDrawPasses;
    TaskManager* const tasks = gTasks;
    tasks->DrawQueue::Register(&passes[0].task, 0x1000);
    tasks->DrawQueue::Register(&passes[1].task, 0x2000);
    tasks->DrawQueue::Register(&passes[2].task, 0x3000);
    tasks->DrawQueue::Register(&passes[3].task, 0x4000);
    tasks->DrawQueue::Register(&passes[4].task, 0x8000);
    tasks->DrawQueue::Register(&passes[5].task, 0xC001);
}
