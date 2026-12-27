#include "game/Task.h"

// Save the successor first. A task can unlink itself from inside its callback.
int Scheduler::Run(u32 events, s32 (ScheduledTask::*method)(u32)) {
    Link* end = &this->tail;
    Link* item = this->head.next;
    while (item != end) {
        Link* next = item->next;
        if (!IsBlocked(item->value->priority)) {
            (item->value->*method)(events);
        }
        item = next;
    }
    return 0;
}

template <class T> void TaskList<T>::Schedule(T* task, u32 priority) {
    Link* end = &this->tail;
    task->priority = priority;
    Link* item = this->head.next;
    while (item != end && item->value->priority < priority) {
        item = item->next;
    }
    item = item->prev;
    Insert(item, task);
}

template <class T> int TaskList<T>::Dispatch(u32 events, s32 (T::*method)(u32)) {
    Link* item = this->head.next;
    Link* end = &this->tail;
    while (item != end) {
        Link* next = item->next;
        (item->value->*method)(events);
        item = next;
    }
    return 0;
}

template <class T> void TaskList<T>::ForEach(void (T::*method)()) {
    Link* item = this->head.next;
    Link* end = &this->tail;
    while (item != end) {
        Link* next = item->next;
        (item->value->*method)();
        item = next;
    }
}

template <class T> void TaskList<T>::Insert(Link* after, T* task) {
    task->InsertAfter(after);
}

template struct TaskList<ScheduledTask>;
template struct TaskList<DrawTask>;
template struct TaskList<UpdateTask>;
