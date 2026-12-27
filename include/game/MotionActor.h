#ifndef GAME_MOTION_ACTOR_H
#define GAME_MOTION_ACTOR_H

#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/MotionPose.h"
#include "game/State.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/PetController.h"
union MotionVector {
    Vec vector;
    f32 component[3];
};

struct ActorMoveRequest {
    s32 room;
    MotionVector position;
    MotionVector direction;
    bool active;
};

struct ActorJumpRequest {
    MotionVector destination;
    MotionVector delta;
    f32 distance;
};
struct SmallResidentSlot;
typedef PositionedActor MotionActorBase;
typedef SmallResidentSlot MotionModel;
#else
struct ActorLocations {
    u8 data[0x11CC8];
    s32 carried;
    u8 data11CCC[0x29C78 - 0x11CCC];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    bool IsCarrying(s32 id) const {
        return carried == id;
    }

    void SetDirection(s32 id, const Vec& v) {
        CopyVector(&directions[id], &v);
    }

    void SetPosition(s32 id, s32 room, const Vec& v) {
        rooms[id] = room;
        CopyVector(&positions[id], &v);
    }

    const Vec& Position(s32 id) const {
        return positions[id];
    }
};

struct ActorEventBase {
    virtual ~ActorEventBase();
    virtual s32 OnEvent(StateEvent*);
};

struct ActorReceiver : ActorEventBase {
    ActorReceiver();
    virtual ~ActorReceiver();
    virtual s32 Interact(void*);

    s32 group;
    s32 scene;
    s32 region;
};

template <int N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorReceiver {};

struct MotionActorBase : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    MotionActorBase(s32, s32, s32);
    virtual ~MotionActorBase();

    void* owner;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    u32 flags;
};

struct MotionModel {
    virtual ~MotionModel();
    virtual void Update();
    virtual bool Visible(Vec, Vec, const Vec*, const Vec*, f32);
    s32 id;
    u8 data[0xC];
    void* handle;
};
#endif

// The actor owns an inline LinkedMapObject whose pose points back to its base.
struct MotionCollider : MapObjectBase {
    MotionCollider();
    virtual ~MotionCollider();
    virtual void Attach();
    virtual void Detach();
    virtual s32 Kind();
    virtual Vec* Position();
    virtual Vec* Heading();
    virtual void Matrices(Mtx, Mtx);
#ifdef AWL_HOST
    virtual s32 ContactActorId() const { return pose->id; }
#endif
    MotionActorBase* pose;
};

struct MotionActor : MotionActorBase, Task {
    MotionActor(s32, s32);
    virtual ~MotionActor();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
#else
    virtual s32 OnEvent(StateEvent*);
    virtual s32 Interact(void*);
#endif

    s32 id;
    MotionModel* model;
    MotionCollider collider;
    MotionPose pose;
    bool hidden;
    s32 state;
    s32 previous;
    u8 level;
    u32 minutes;
    u32 minuteLimit;
    u32 hours;
    u32 hourLimit;
    bool pending;
    bool flag;
    GameTime time;
    u8 variant;
    u32 delay;
    u32 interval;
    u8 choice;
#ifdef AWL_HOST
    s32 sender;
    ActorMoveRequest move;
    ActorJumpRequest jump;
    PetArc jumpMotion;
#else
    s32 field18C;
    s32 field190;
    Vec point;
    Vec heading;
    u32 field1AC;
    Vec offset;
    Vec velocity;
    f32 distance;
    Vec start;
    Vec end;
    Vec step;
    f32 rate;
    bool active;
    s32 elapsed;
    s32 duration;
#endif
    u32 timer;
    s32 animation;
    s32 mode;
    f32 speed;

    void SetHeading(const Vec& dir) {
        CopyVector(&direction, &dir);
    }

    void TickHour() {
        if (hourLimit > hours) {
            ++hours;
        } else if (pending == true) {
            pending = false;
        }
    }

    void TickMinute() {
        if (state == 17) {
            if (minutes < minuteLimit) {
                ++minutes;
            }
            return;
        }
        if (state != 18 && minutes != 0) {
            --minutes;
        }
    }
};

#ifdef AWL_HOST
struct SimpleMotion : MotionActor {
    SimpleMotion* Motion() { return this; }
    void Restore();
    void Play(s32 clip, f32 speed, bool force = false);
    void SetMode(s32 mode);
    void Enter(s32 mode, s32 clip);
};
#endif

struct MotionStateEntry {
    s32 (MotionActor::*enter)(s32);
    s32 (MotionActor::*update)(u32);
    s32 (MotionActor::*tick)(StateEvent*);
    s32 (MotionActor::*end)(StateEvent*);
    s32 (MotionActor::*event)(StateEvent*);
};

extern "C" {
extern MotionStateEntry lbl_802C80C0[];
#ifndef AWL_HOST
s32 SetActorLocation(ActorLink<2>&, s32, const Vec*);
#endif
}

#endif
