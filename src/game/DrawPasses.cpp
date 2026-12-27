#include "game/Task.h"

#ifdef AWL_HOST
DrawTask* const* DrawPassTasks();
#else
struct DrawPass {
    u8 state[0xC];
    DrawTask task;
};

extern DrawPass gDrawPasses[6];
#endif

void QueueDrawPasses() {
#ifdef AWL_HOST
    DrawTask* const* passes = DrawPassTasks();
    static const u32 priorities[] = {0x1000, 0x2000, 0x3000, 0x4000, 0x8000, 0xC001};
    for (int i = 0; i < 6; ++i) {
        gTasks->DrawQueue::Register(passes[i], priorities[i]);
    }
#else
    DrawPass* const passes = gDrawPasses;
    TaskManager* const tasks = gTasks;
    tasks->DrawQueue::Register(&passes[0].task, 0x1000);
    tasks->DrawQueue::Register(&passes[1].task, 0x2000);
    tasks->DrawQueue::Register(&passes[2].task, 0x3000);
    tasks->DrawQueue::Register(&passes[3].task, 0x4000);
    tasks->DrawQueue::Register(&passes[4].task, 0x8000);
    tasks->DrawQueue::Register(&passes[5].task, 0xC001);
#endif
}
