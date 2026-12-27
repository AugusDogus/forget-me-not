#include "game/ActorTarget.h"
#include "game/Memory.h"
#include "game/DisplayObject.h"
#include "game/Task.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "sdk/farm_work.h"
#else
struct FarmWorkEntry {
    virtual ~FarmWorkEntry();
};

struct FarmWorkSlot : FarmWorkEntry {
    FarmWorkSlot();
    virtual ~FarmWorkSlot();
    void* data;
    void* object;
};

struct FarmWorkPool {
    u32 id;
    u32 modelSize;
    u32 displaySize;
    u32 groupModelSize;
    u32 groupDisplaySize;
    u32 count;
    FarmWorkSlot* slots;
    u8* storage;
    u32 stride;
    u8 pool[0x24];
};

struct FarmWorkObject {
    u32 id;
    FarmWorkPool* owner;
};
#endif

extern "C" {
u32 GetMaxCropModelBytes(void*);
u32 GetMaxTreeModelBytes(void*);
u32 GetMaxCropVertexBytes(void*);
#ifndef AWL_HOST
void InitializeRingBuffer(void*, void*, u32, u32, void*);
void* AllocateRingBufferSlot(void*, const char*, s32);
#endif

void InitializeFarmWorkPool(FarmWorkPool* self, void* resource, u32 count) {
    self->modelSize = GetMaxCropModelBytes(resource);
    self->displaySize = DisplayObjectSize(2);
    self->groupModelSize = GetMaxTreeModelBytes(resource);
    self->groupDisplaySize = DisplayObjectSize(2) * 3;
    u32 elementSize = GetMaxCropVertexBytes(resource);
    u32 stride = self->modelSize + self->displaySize;
    u32 groupStride = self->groupModelSize + self->groupDisplaySize;
    if (stride < groupStride) {
        stride = groupStride;
    }
    self->slots = new ("ObjectFarmWork.cpp", 0x35) FarmWorkSlot[count];
    self->stride = stride;
    self->storage = new ("ObjectFarmWork.cpp", 0x39) u8[stride * count];
#ifdef AWL_HOST
    self->count = count;
    InitializeRingBuffer(&self->pool, NULL, 4, elementSize, NULL);
}

void AcquireFarmWorkVertexBuffer(FarmWorkSlot* self, void** out, int) {
    *out = AllocateRingBufferSlot(&self->owner->pool);
#else
    InitializeRingBuffer(self->pool, NULL, 4, elementSize, NULL);
}

void AcquireFarmWorkVertexBuffer(FarmWorkObject* self, void** out) {
    *out = AllocateRingBufferSlot(self->owner->pool, "ObjectFarmWork.cpp", 0x8E);
#endif
}
}

#ifdef AWL_HOST
#include "game/FieldActor.h"
extern "C" s32 HandleInteractionDialogueEvent(InteractionTask*, ItemMessage*);
extern "C" void GetInteractionTaskTargetId(InteractionTask*, TargetId*);

s32 InteractionTask::Receive(ItemMessage* event) {
    return HandleInteractionDialogueEvent(this, event);
}

void InteractionTask::GetTarget(TargetId* target) {
    GetInteractionTaskTargetId(this, target);
}
#else
struct EventTarget {
    virtual ~EventTarget() {}

    virtual void Describe(void*);
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void OnEvent(void*);
};

template <s32 N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorId {
    s32 SetLocation(s32 room, Vec* position);
};

struct PositionedActor : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorTransform transform;

    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct InteractableActor : PositionedActor, ListNode<InteractableActor> {
    explicit InteractableActor(s32 id)
        : PositionedActor(id, 6, 0), ListNode<InteractableActor>(this) {}

    virtual ~InteractableActor();
};

struct InteractionTask : InteractableActor, Task {
    s32 item;
    s32 state;

    InteractionTask(s32 id, s32 item, Vec* point, const Vec* facing, f32 radius, f32 angle);
    ~InteractionTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual void Describe(void*);
    virtual void OnEvent(void*);
};

#endif
extern "C" f64 cos(f64);

InteractionTask::InteractionTask(s32 id, s32 kind, Vec* point, const Vec* facing, f32 radius,
                                 f32 angle)
    : InteractableActor(id), item(kind), state(0) {
#ifdef AWL_HOST
    SetLocation(1, point);
    direction = *facing;
    if (radius > 0.0f)
        rangeSquared = radius * radius;
    if (angle > 0.0f)
        cosine = cos(angle);
#else
    ActorLink<2>::SetLocation(1, point);
    transform.direction = *facing;
    if (radius > 0.0f)
        transform.rangeSquared = radius * radius;
    if (angle > 0.0f)
        transform.cosine = cos(angle);
#endif
}

InteractionTask::~InteractionTask() {}

struct InteractionComplete {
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

    explicit InteractionComplete(s32 source)
        : sender(source), kind(28), data(NULL), item(0), target(1), type(-1), area(-1),
          room(0), position(origin), radius(0.0f) {}

    virtual ~InteractionComplete() {}
};

#ifndef AWL_HOST
extern GameTime* gClock;
#endif

extern "C" {
#ifdef AWL_HOST
bool IsDialogueWindowActive();
#else
s32 SetActorLocation(ActorLink<2>&, s32, Vec*);
extern void* gSaveGame;
#endif
s32 SendActorMessage(InteractionComplete*);
extern void* gDialogTask;

s32 TickInteractionTask(InteractionTask* self) {
    bool enabled;
    switch (self->item) {
    case 0x1A6:
#ifdef AWL_HOST
        enabled = gSaveGame->facility0;
#else
        enabled = Field<bool>(gSaveGame, 0x299A4);
#endif
        break;
    case 0x1B0:
        enabled = gClock->Chapter() != 0;
        break;
    default:
        enabled = true;
        break;
    }
#ifdef AWL_HOST
    self->SetLocation(enabled ? 1 : 0, &self->position);
#else
    Vec* position = &self->transform.position;
    SetActorLocation(*self, enabled ? 1 : 0, position);
#endif
    switch (self->state) {
    case 2:
#ifdef AWL_HOST
        if (!IsDialogueWindowActive())
#else
        if (Field<s32>(gDialogTask, 0x48) == 0)
#endif
            self->state = 3;
        break;
    }
    return 0;
}

s32 EndInteractionTaskUpdate(InteractionTask* self) {
    switch (self->state) {
    case 3: {
        InteractionComplete event(self->id);
        SendActorMessage(&event);
    }
        self->state = 0;
        break;
    }
    return 0;
}
}
