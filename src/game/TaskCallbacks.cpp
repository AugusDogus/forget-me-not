#include "game/TaskCallbacks.inl"

TaskLinks::~TaskLinks() {}

s32 UpdateTask::LateUpdate(u32) {
    return 0;
}

s32 DrawTask::Draw(u32) {
    return 0;
}

s32 ScheduledTask::EndUpdate(u32) {
    return 0;
}

s32 ScheduledTask::Tick(u32) {
    return 0;
}
