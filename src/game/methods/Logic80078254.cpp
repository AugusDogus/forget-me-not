#include "game/Task.h"
#include "game/Field.h"
#include "game/ResidentRecord.h"
#include "game/RoomActors.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/FrameEvents.h"
#include "game/IdMapController.h"
#include "game/Item.h"
#include "game/MapContacts.h"
#include "game/MapObject.h"
#include "game/Memory.h"

extern "C" void ClearResidentLocationHistory(ResidentRecord* history) {
    for (s32 i = 0; i < 3; ++i) {
        history->visited[i] = 0;
    }
}

extern "C" void MarkResidentTopicLineSeen(ResidentRecord* resident, s32 topic, s32 line) {
    resident->flags[line + topic * 3].Set();
}

extern "C" void MarkChildTopicLineSeen(ResidentRecord* resident, s32 topic, s32 line) {
    resident->flags[line + topic * 3].Set();
}

extern "C" void MarkResidentGreetingLineSeen(ResidentRecord* resident, s32 index) {
    resident->options[index].Set();
}

#ifdef AWL_HOST
typedef Resident ResidentActor;
#else
struct EventSource {
    virtual ~EventSource() {}

    virtual s32 Handle(void*);
};

struct ActorEvents : EventSource {
    ActorEvents() : first(-1), second(-1), third(-1) {}

    virtual ~ActorEvents() {}

    virtual void Query(void*);
    s32 first;
    s32 second;
    s32 third;
};

template <int N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorEvents {
    virtual ~ActorLink();
};

struct ActorBase : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorBase(s32 id, s32 kind, s32 flags);
    virtual ~ActorBase();
    u8 field48[4];
    Vec position;
    Vec heading;
    s32 room;
    f32 cosAngle;
    f32 radiusSquared;
};

struct ActorFlags : BitMask<1> {
    ActorFlags() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct ActorMode {
    ActorMode(s32 variant, s32 flags);
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};

struct ResidentActor;

struct ResidentMapObject : MapObjectBase {
    ResidentMapObject() : pose(NULL) {}

    ~ResidentMapObject() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    ResidentActor* pose;
};

struct ResidentActor : ActorBase, Task {
    ResidentActor(s32 actor, s32 arg);
    virtual ~ResidentActor();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Handle(void* event);
    virtual void Query(void* result);

    s32 id;
    ResidentMapObject object;
    MapContact contact;
    ActorMode mode;
    s32 state;
    s32 targetMode;
    Vec target;
    f32 speed;
    s32 field148;
    u32 history;
    s32 location;
    GameTime time;
    ActorFlags flags;
    u8 action[0x360];
};

#endif

#ifdef AWL_HOST
typedef ResidentHeldItem HeldItem;
typedef IdHistory ResidentHistory;
#else
struct ResidentMask : BitMask<5> {
    ResidentMask() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct ResidentGroupMask : BitMask<1> {
    ResidentGroupMask() {
        Clear();
    }
};

struct HeldItem {
    HeldItem();
    virtual ~HeldItem();
    s32 actor;
    s32 item;
    GplInstance* instance;
};

struct ResidentHistory {
    virtual ~ResidentHistory() {
        Clear();
    }

    void Clear();
    IdRecord records[IdHistory::Capacity];
};
#endif

struct ResidentManager;
extern "C" ResidentManager* roomActorsAlias;

#ifdef AWL_HOST
struct ResidentManager : RoomActors, Singleton<ResidentManager, &roomActorsAlias> {
#else
struct ResidentManager : Singleton<ResidentManager, &roomActorsAlias> {
#endif
    ResidentManager();
    ~ResidentManager();

#ifndef AWL_HOST
    ResidentActor* residents[34];
    u32 flag88, flag8C, flag90, flag94, flag98, flag9C, flagA0;
    ResidentMask mask;
    ResidentGroupMask groups;
    HeldItem items[2];
#endif
    ResidentHistory history;
};

extern "C" {
s32 ResolveEventActorId(s32);
void InitializeResidentHeldItemSlot(HeldItem*);
void ReleaseResidentHeldItemModel(HeldItem*);
void ResetResidentHeldItemSlot(HeldItem*);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
void DestroyResidentActors(ResidentManager*);
}

ResidentManager::ResidentManager()
#ifdef AWL_HOST
    : RoomActors(), Singleton<ResidentManager, &roomActorsAlias>(this) {
#else
    : Singleton<ResidentManager, &roomActorsAlias>(this), flag88(0), flag8C(0), flag90(0), flag94(0),
      flag98(0), flag9C(0), flagA0(0) {
#endif
    for (s32 i = 0; i < 34; ++i)
        residents[i] = NULL;
    mask.Clear();
    groups.Clear();
#ifdef AWL_HOST
    history.Clear();
#endif
}

ResidentManager::~ResidentManager() {
    DestroyResidentActors(this);
}

#ifdef AWL_HOST
IdHistory& AwlResidentMapHistory() {
    return roomActorsAlias->history;
}

extern "C" void AwlCreateRoomActors(const char* source, int line) {
    new (source, line) ResidentManager;
}

extern "C" void AwlDestroyRoomActors() {
    delete roomActorsAlias;
}
#endif

extern "C" {
void CreateResidentActors(ResidentManager* self, s32 arg) {
    TaskManager* tasks = TaskManager::Instance();
    for (s32 slot = 1; slot < 34; ++slot) {
        if (!self->residents[slot]) {
            s32 id = RoomActors::ActorId(slot);
            self->residents[slot] =
                new ("ObjectNPCManager.cpp", 83) ResidentActor(ResolveEventActorId(id), arg);
            tasks->Register(self->residents[slot], 0xB000);
        }
    }
    for (u32 i = 0; i < 2; ++i)
        InitializeResidentHeldItemSlot(&self->items[i]);
}

void DestroyResidentActors(ResidentManager* self) {
    for (s32 slot = 1; slot < 34; ++slot) {
        if (self->residents[slot]) {
            delete self->residents[slot];
            self->residents[slot] = NULL;
        }
    }
    for (u32 i = 0; i < 2; ++i)
        ReleaseResidentHeldItemModel(&self->items[i]);
    self->history.Clear();
}

s32 GetResidentHeldItem(const ResidentManager* self, s32 actor) {
    for (u32 i = 0; i < 2; ++i)
        if (actor == self->items[i].actor)
            return self->items[i].item;
    return NoItem;
}

void ClearResidentHeldItem(ResidentManager* self, s32 actor) {
    for (u32 i = 0; i < 2; ++i) {
        if (actor == self->items[i].actor) {
            ResetResidentHeldItemSlot(&self->items[i]);
            break;
        }
    }
}

void ReleaseResidentHeldItemModel(HeldItem* self) {
    if (self->instance) {
        ReleaseDisplayObject(&self->instance);
        self->instance = NULL;
        self->actor = -1;
        self->item = NoItem;
    }
}

GplInstance* ConfigureResidentHeldItemModel(HeldItem* self, s32 actor, s32 id) {
    const ItemInfo* item = itemTable;
    item += id;
    SetItemDisplayModel(&item, &self->instance);
    self->actor = actor;
    self->item = id;
    return self->instance;
}
}
