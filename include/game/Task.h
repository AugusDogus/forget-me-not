#ifndef GAME_TASK_H
#define GAME_TASK_H

#include "dolphin/types.h"
#include "game/List.h"
#include "game/PackedArray.h"
#include "game/Singleton.h"

struct DrawTask : ListNode<DrawTask> {
    DrawTask() : ListNode<DrawTask>(this), priority(0) {}
    u32 priority;
    virtual void Unlink();
    virtual s32 Draw(u32 events);
};

struct UpdateTask : ListNode<UpdateTask> {
    UpdateTask() : ListNode<UpdateTask>(this), priority(0) {}
    u32 priority;
    virtual void Unlink();
    virtual s32 LateUpdate(u32 events);
};

struct ScheduledTask : ListNode<ScheduledTask> {
    ScheduledTask() : ListNode<ScheduledTask>(this), priority(0) {}
    u32 priority;
    virtual void Unlink();
    virtual s32 BeginUpdate(u32 events) = 0;
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
};

// Three independent links let one object belong to all three queues.
struct TaskLinks : ScheduledTask, DrawTask, UpdateTask {
    virtual ~TaskLinks();
};

struct TaskControl {
    virtual ~TaskControl() {}
};

// The task interface adds a fourth virtual table after the three links.
struct Task : ScheduledTask, DrawTask, UpdateTask, TaskControl {
    virtual ~Task() {}
};


template <class T> struct TaskList : IntrusiveList<T> {
    typedef ListNode<T> Link;
    virtual bool IsBlocked(u32) { return false; }
    void Insert(Link* after, T* task);
    void Schedule(T* task, u32 priority);
    int Dispatch(u32 events, s32 (T::*method)(u32));
    void ForEach(void (T::*method)());
};

struct DrawQueue : TaskList<DrawTask> {
    void Register(DrawTask* task, u32 priority);
    void Draw(u32 events);
    void Clear();
};

struct UpdateQueue : TaskList<UpdateTask> {
    void Register(UpdateTask* task, u32 priority);
    void Update(u32 events);
    void Clear();
};

struct PriorityBit : PackedValue {
    PriorityBit(const PackedValue& bit) : PackedValue(bit) {}
    virtual ~PriorityBit() {}
    void Set() { value = 1; }
    void Assign(bool enabled) { value = enabled; }
};

struct PackedBits : PackedArray {
    PackedBits(u32 size, u8* buffer) : PackedArray(1, size, buffer, 0) {}
};

template <u32 bytes> struct BitMask : PackedBits {
    BitMask() : PackedBits(bytes, storage) {}
    u8 storage[bytes];
};

struct PriorityMask : BitMask<3> {
    PriorityMask() { Clear(); }
    PriorityBit operator[](u32 index);
};

struct Scheduler : TaskList<ScheduledTask> {
    Scheduler() { blocked.Clear(); }
    virtual bool IsBlocked(u32 priority);
    int Run(u32 events, s32 (ScheduledTask::*method)(u32));
    u32 Group(u32 priority);
    void Block(u32 priority);
    PriorityMask blocked;
};

struct TaskManager;
extern TaskManager* gTasks;

struct TaskManager : Scheduler, DrawQueue, UpdateQueue, Singleton<TaskManager, &gTasks> {
    TaskManager();
    virtual ~TaskManager();
    void Register(Task* task, u32 priority);
    void BeginUpdate(u32 events);
    void Update(u32 events);
    void EndUpdate(u32 events);
};

void QueueDrawPasses();

#endif
