#ifndef GAME_RESIDENT_ACTOR_H
#define GAME_RESIDENT_ACTOR_H

#include "game/FieldActor.h"
#include "game/GameTime.h"
#include "game/MapContacts.h"
#include "game/MapObject.h"

struct ResidentPlaybackMode {
    s32 mode, variant;
    f32 time;
    s32 flags;
};

struct ResidentTarget {
    s16 id;
    u8 flags;
    ResidentPlaybackMode motion;
};

struct ResidentGaze {
    s32 state;
    Vec target;
    f32 progress;
};

// On the host the three virtual actor links and the scheduler have different
// offsets. Use the shared actor bases for both placement and task registration.
struct Resident : PositionedActor, Task, ResidentPlaybackMode {
    Resident(s32 actor, s32 resume);
    virtual ~Resident();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Receive(ItemMessage* event);
    virtual void GetTarget(TargetId* result);

    struct Object : LinkedMapObject {
        explicit Object(Resident& actor) : actor(actor) { pose = NULL; }
        virtual s32 Kind() { return actor.room; }
        virtual Vec* Position() { return &actor.position; }
        virtual Vec* Heading() { return &actor.direction; }
        Resident& actor;
    };

    s32 id;
    Object object;
    MapContact contact;
    s32 state;
    ResidentGaze gaze;
    u32 waypointCount;
    u32 history;
    s32 location;
    GameTime time;
    PriorityMask flags;

    // Each slot holds a placement-constructed polymorphic object. Reserve
    // space for native pointers independently so replacing one preserves its peers.
    u8 taskStorage[0x40] __attribute__((aligned(8)));
    u8 behaviorStorage[0x40] __attribute__((aligned(8)));
    u8 mainStorage[0x200] __attribute__((aligned(8)));
    u8 priorityStorage[0x40] __attribute__((aligned(8)));
    u8 secondaryStorage[0x100] __attribute__((aligned(8)));
    Vec waypoints[32];
};

#endif
