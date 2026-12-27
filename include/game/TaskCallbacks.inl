#ifndef GAME_TASK_CALLBACKS_INL
#define GAME_TASK_CALLBACKS_INL

#include "game/Task.h"

// These first virtual methods control emission of the three queue vtables.
inline void UpdateTask::Unlink() {
    Detach();
}

inline void DrawTask::Unlink() {
    Detach();
}

inline void ScheduledTask::Unlink() {
    Detach();
}

#endif
