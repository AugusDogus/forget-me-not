#include "game/ActorTarget.h"
#include "game/Task.h"
#include "game/Directions.h"
#include "game/Frame.h"

struct TargetId {
    s32 kind;
    s32 index;
};

struct ItemMessage;

struct EventTarget {
    virtual ~EventTarget() {}

    virtual s32 Receive(ItemMessage*);
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void GetTarget(TargetId*);
};

struct ItemGroup : ListNode<ItemGroup>, virtual ActorId {};

struct ItemGroup14 : ListNode<ItemGroup14>, virtual ActorId {};

struct ItemGroup59 : ListNode<ItemGroup59>, virtual ActorId {
    ActorTransform transform;
};

struct LinkedActor : ItemGroup, ItemGroup14, ItemGroup59 {
    LinkedActor(s32 id, s32 type, s32 group);
    virtual ~LinkedActor();
};

struct PositionedActor : LinkedActor {
    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 type;
    s32 area;
    s32 room;
    Vec position;
    f32 radius;

    ItemMessage(s32 target, s32 kind, s32 item, s32 sender)
        : sender(sender), kind(kind), data(NULL), item(item), target(target), type(-1),
          area(-1), room(0), position(origin), radius(0.0f) {}

    virtual ~ItemMessage() {}
};

struct TimerActor : PositionedActor, Task {
    s32 target;
    u32 deadline;

    TimerActor();
    virtual ~TimerActor();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
};

extern "C" {
void DisarmActorTimer(TimerActor*);
s32 SendActorMessage(ItemMessage*);
}

TimerActor::TimerActor() : PositionedActor(0x7B3, 1, 0), target(-1), deadline(0) {
    DisarmActorTimer(this);
}

s32 TimerActor::EndUpdate(u32) {
    if (deadline >= GetFrameCount()) {
        return 0;
    }
    DisarmActorTimer(this);
    ItemMessage message(target, 28, 0, id);
    SendActorMessage(&message);
    return 0;
}

void TimerActor::GetTarget(TargetId* result) {
    result->kind = 0x33;
    result->index = -1;
}

s32 TimerActor::Tick(u32) {
    return 0;
}

s32 TimerActor::BeginUpdate(u32) {
    return 0;
}

s32 TimerActor::Draw(u32) {
    return 0;
}

s32 TimerActor::LateUpdate(u32) {
    return 0;
}

TimerActor::~TimerActor() {}

#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/world.h"

Task* AwlCreateWorldTimer() {
    return new ("SceneWorldMap.cpp", 137) TimerActor;
}
#endif
