#ifndef GAME_FIELD_ACTOR_H
#define GAME_FIELD_ACTOR_H

#include "dolphin/mtx.h"
#include "game/Task.h"

struct TargetId {
    s32 kind;
    s32 index;
};

template <class T> struct GroupList : IntrusiveList<T> {};

struct ItemMessage;

struct EventTarget {
    virtual ~EventTarget() {}

    virtual s32 Receive(ItemMessage*);
};

struct ActorId : EventTarget {
    s32 id;
    s32 type;
    s32 group;

    ActorId() : id(-1), type(-1), group(-1) {}

    virtual ~ActorId() {}

    virtual void GetTarget(TargetId*);
};

struct ItemGroup : ListNode<ItemGroup>, virtual ActorId {};

struct ItemGroup14 : ListNode<ItemGroup14>, virtual ActorId {};

struct ItemGroup59 : ListNode<ItemGroup59>, virtual ActorId {
    GroupList<ItemGroup59>* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 rangeSquared;

    s32 SetLocation(s32 room, Vec* point);
};

struct LinkedActor : ItemGroup, ItemGroup14, ItemGroup59 {
    LinkedActor(s32 id, s32 type, s32 group);
    virtual ~LinkedActor();
};

struct PositionedActor : LinkedActor {
    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct InteractableActor : PositionedActor, ListNode<InteractableActor> {
    explicit InteractableActor(s32 id)
        : PositionedActor(id, 6, 0), ListNode<InteractableActor>(this) {}

    virtual ~InteractableActor();
};

#ifdef AWL_HOST
struct InteractionTask : InteractableActor, Task {
    s32 item;
    s32 state;

    InteractionTask(s32 id, s32 item, Vec* point, const Vec* facing, f32 radius, f32 angle);
    ~InteractionTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
};
#endif

template <s32 Id> struct FieldActor : InteractableActor, Task {
    s32 state;

    FieldActor();
    virtual ~FieldActor();
    s32 Tick(u32);
    s32 BeginUpdate(u32);
    s32 EndUpdate(u32);
    s32 Draw(u32);
    s32 Receive(ItemMessage*);
    void GetTarget(TargetId*);
};

template <> FieldActor<77>::FieldActor();
template <> FieldActor<78>::FieldActor();
template <> FieldActor<79>::FieldActor();
template <> FieldActor<77>::~FieldActor();
template <> FieldActor<78>::~FieldActor();
template <> FieldActor<79>::~FieldActor();
template <> void FieldActor<77>::GetTarget(TargetId* target);

struct FieldActor80 : InteractableActor, Task {
    s32 state;
    u32 deadline;

    FieldActor80(Vec point, const Vec& heading, f32 radius, f32 angle);
    virtual ~FieldActor80();
    s32 Tick(u32);
    s32 BeginUpdate(u32);
    s32 EndUpdate(u32);
    s32 Receive(ItemMessage*);
    void GetTarget(TargetId*);
};

struct DoorActor : InteractableActor, Task {
    s32 pointIndex;
    s32 state;
    s32 visitor;
    f32 angle;
    bool sound;

    DoorActor(s32 id, Vec* point, const Vec* facing, s32 index);
    virtual ~DoorActor();
    s32 BeginUpdate(u32);
    s32 Tick(u32);
    s32 EndUpdate(u32);
    s32 Draw(u32);
    s32 Receive(ItemMessage*);
    void GetTarget(TargetId*);
};

#endif
