#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapContacts.h"
#include "game/MapObject.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/FieldActor.inl"
#include "game/IdMapController.h"
#include "game/ResidentSlots.h"
#include "game/ResidentTask.h"
#include "game/SaveGame.h"

extern "C" {
void PlayResidentStateMotion(Resident*, s32, s32);
void ReleaseResidentMapKey(Resident*);
ResidentSlot* FindSelectedResidentModel(ResidentSlots*, s32, bool);
s32 ResolveActorSlot(s32);
ResidentSlot* LoadBaseResidentSlot(ResidentSlots*, s32);
void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
ResidentPlaybackMode MakeResidentStateMotion(s32 variant, s32 flags);
f64 cos(f64);
}

Resident::~Resident() {
    PlayResidentStateMotion(this, 0, 0);
    GetResidentTask(this)->~ResidentTask();
    object.Detach();
    ReleaseResidentMapKey(this);
    contact.Remove();
    ResidentSlot* actor = FindSelectedResidentModel(gResidentManager, id, false);
    if (actor) {
        actor->Release();
    }
}

Resident::Resident(s32 actor, s32 resume)
    : PositionedActor(actor, 1, 0), ResidentPlaybackMode(MakeResidentStateMotion(0, 0)),
      id(ResolveActorSlot(actor)), object(*this), state(0), gaze(), waypointCount(0),
      history(IdHistory::Capacity), location(0) {
    time.ticks = gClock->ticks;
    ResidentRecord* record = SavedResident(gSaveGame, id);
    LoadBaseResidentSlot(gResidentManager, id);
    flags[0].Set();
    SetResidentRoomAndPosition(this, gSaveGame->rooms[id], gSaveGame->positions[id], true);
    SetResidentHeading(this, gSaveGame->directions[id]);
    cosine = cos(3.14159274f);
    rangeSquared = 6.7599993f;
    object.ConfigureById(id);
    object.Attach();
    object.enabled = record->taskType != 0;
    if (!object.enabled) {
        contact.Remove();
        ReleaseResidentMapKey(this);
    }
    ResidentTask* current = ConstructResidentTask(record->taskType, taskStorage, this, resume != 0);
    SetSavedResidentTaskType(record, current->type);
}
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

#ifdef AWL_HOST
extern "C" s32 ReceiveDefaultActorMessage();
extern "C" void GetDefaultActorTarget(void*, void*);

s32 EventSource::Handle(void*) { return ReceiveDefaultActorMessage(); }
void ActorEvents::Query(void* target) { GetDefaultActorTarget(this, target); }
#endif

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
    virtual s32 Tick(u32 events);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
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

extern "C" {
extern void* gResidentManager;
void PlayResidentStateMotion(ResidentActor*, s32, s32);
void ReleaseResidentMapKey(void*);
Method0<0, 8, void>* FindSelectedResidentModel(void*, s32, s32);
}

ResidentActor::~ResidentActor() {
    PlayResidentStateMotion(this, 0, 0);
    Field<Method1<4, 8, void, s32> >(this, 0x178).Invoke(-1);
    object.Detach();
    ReleaseResidentMapKey(this);
    contact.Remove();
    Method0<0, 8, void>* actor = FindSelectedResidentModel(gResidentManager, id, 0);
    if (actor) {
        actor->Invoke();
    }
}

struct ActorPositions {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

extern "C" {
extern ActorPositions* gSaveGame;
s32 ResolveActorSlot(s32);
s8* GetResidentSave(ResidentActor*);
void LoadBaseResidentSlot(void*, s32);
void SetResidentRoomAndPosition(ResidentActor*, s32, const Vec&, bool);
void SetResidentHeading(ResidentActor*, const Vec&);
f64 cos(f64);
s32* ConstructResidentTask(s32, void*, ResidentActor*, s32);
s8 SetSavedResidentTaskType(s8*, s32);
}

ResidentActor::ResidentActor(s32 actor, s32 arg)
    : ActorBase(actor, 1, 0), id(ResolveActorSlot(actor)), object(), mode(0, 0), state(0), targetMode(0),
      target(origin), speed(0.0f), field148(0), history(36), location(0) {
    time.ticks = gClock->ticks;
    s8* record = GetResidentSave(this);
    LoadBaseResidentSlot(gResidentManager, id);
    flags.Clear();
    flags[0].Set();
    ActorPositions* save = gSaveGame;
    s32 roomId = save->rooms[id];
    const Vec& src = save->positions[id];
    Vec point = src;
    SetResidentRoomAndPosition(this, roomId, point, true);
    SetResidentHeading(this, save->headings[id]);
    cosAngle = cos(3.14159274f);
    radiusSquared = 6.7599993f;
    object.ConfigureById(id);
    object.pose = this;
    object.Attach();
    bool enabled = record[6] != 0;
    object.enabled = enabled;
    if (!enabled) {
        contact.Remove();
        ReleaseResidentMapKey(this);
    }
    s32* current = ConstructResidentTask(record[6], action, this, arg);
    SetSavedResidentTaskType(record, *current);
}
#endif
