#ifndef GAME_PET_CONTROLLER_H
#define GAME_PET_CONTROLLER_H

#include "game/PetSave.h"
#include "game/MapObject.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
struct ResidentSlot;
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

#endif

struct PetController;

struct PetMapObject : MapObjectBase {
    PetMapObject() : pose(NULL) {}

    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Attach();
    void Detach();
    void Matrices(Mtx world, Mtx inv);
    PetController* pose;
};

struct PetArc {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool active;
    s32 timer;
    s32 interval;

    PetArc()
        : position(origin), velocity(origin), acceleration(origin), speed(0.2f), active(true),
          timer(0), interval(0) {}
};

#ifdef AWL_HOST
struct PetController : PositionedActor, Task {
#else
struct PetController : ActorBase, Task {
#endif
    PetController(s32 modelId, s32 actor, bool persistent, u8 index);
    virtual ~PetController();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
#else
    virtual s32 Handle(void* event);
    virtual void Query(void* result);
#endif

    s32 id;
#ifdef AWL_HOST
    ResidentSlot* model;
#else
    void* model;
#endif
    PetMapObject object;
    bool saved;
    s32 mode;
    s32 phase;
    Vec point;
    Vec target;
    s32 field120;
    Vec step;
    Vec offset;
    f32 speed;
    PetArc arc;
    u32 frames;
    s32 animation;
    s32 animationMode;
    f32 rate;
    s32 variation;
    PetPose status;
    bool hidden;
#ifdef AWL_HOST
    // The actor path includes hidden and ends on a native pointer boundary.
    s32 state __attribute__((aligned(sizeof(void*))));
#else
    s32 state;
#endif
    s32 field64;
    s32 field68;
    s32 timer;
    s32 interval;
    u32 elapsed;
    u32 limit;
    u8 variant;
    bool expired;
    bool field1FE;
    GameTime time;

    void Load(const PetSave& pet);

#ifdef AWL_HOST
    PetPose& Pose() { return status; }
    Vec& Position() { return position; }
    Vec& Direction() { return direction; }
    MapObjectBase& Collision() { return object; }
    s32& Recipient() { return mode; }
    bool Mode() const { return saved; }
    bool& Arrived() { return status.active; }
    u8& CollisionEnabled() { return object.enabled; }
    s32& Room() { return status.room; }

#endif
};

#ifdef AWL_HOST
struct VariantMotion : PetController {
    void Restore();
    void Play(s32 clip, s32 variation, f32 speed, bool force = false);
    void SetMode(s32 mode);
    void Enter(s32 mode, s32 clip, s32 variation);
};
#endif

#endif
