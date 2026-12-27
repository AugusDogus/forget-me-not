#include "game/Task.h"

void TaskManager::Register(Task* task, u32 priority) {
    Scheduler::Schedule(task, priority);
}

void TaskManager::BeginUpdate(u32 events) {
    Run(events, &ScheduledTask::BeginUpdate);
}

void TaskManager::Update(u32 events) {
    Run(events, &ScheduledTask::Tick);
}

void TaskManager::EndUpdate(u32 events) {
    Run(events, &ScheduledTask::EndUpdate);
}

bool Scheduler::IsBlocked(u32 priority) {
    u32 index = Group(priority);
    return blocked[index].value != 0;
}

u32 Scheduler::Group(u32 priority) {
    return priority >> 12;
}

#ifdef __MWERKS__
#pragma push
#pragma optimization_level 1
#endif
void Scheduler::Block(u32 priority) {
    Scheduler* const manager = this;
    manager->blocked[priority >> 12].Set();
}

#ifdef __MWERKS__
#pragma pop
#endif

void DrawQueue::Register(DrawTask* task, u32 priority) {
    Schedule(task, priority);
}

void DrawQueue::Clear() {
    ForEach(&DrawTask::Unlink);
}

void DrawQueue::Draw(u32 events) {
    Dispatch(events, &DrawTask::Draw);
}

void UpdateQueue::Register(UpdateTask* task, u32 priority) {
    Schedule(task, priority);
}

void UpdateQueue::Clear() {
    ForEach(&UpdateTask::Unlink);
}

void UpdateQueue::Update(u32 events) {
    Dispatch(events, &UpdateTask::LateUpdate);
}
