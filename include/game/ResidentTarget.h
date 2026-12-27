#ifndef GAME_RESIDENT_TARGET_H
#define GAME_RESIDENT_TARGET_H

#include "game/ResidentAction.h"
#include "game/RoomActors.h"

struct Class_802A9974 : ResidentAction {
    enum State { Pending, Accepted, Rejected };
    Class_802A9974(Resident* actor, const ResidentTarget& value)
        : ResidentAction(6, actor), target(value), state(Pending) {}
    virtual ~Class_802A9974();
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Query(void* result);

    ResidentTarget target;
    State state;
};

typedef Class_802A9974 ResidentTargetCheck;
struct Class_802A9918 : ResidentAction {
    enum State { Idle, Retry, Prepared };
    Class_802A9918(Resident*, const ResidentTarget&);
    virtual ~Class_802A9918();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);

    ResidentTarget target;
    ResidentPlaybackMode saved;
    bool lookAt, settled;
    State state;
    struct Turn {
        u32 field00;
        Vec target, direction;
        f32 step;
    } turn;
};

struct ResidentCounter {
    u32 value, maximum, minimum;
    ResidentCounter() : value(0), maximum(0), minimum(0) {}
    void Add(s32 amount);
};

struct Class_802A98BC : ResidentAction {
    Class_802A98BC(Resident*, const ResidentTarget&);
    virtual ~Class_802A98BC();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    bool Advance(bool option);
    s32 Event(void* event);
    void Query(void* result);

    ResidentTarget target;
    ResidentCounter first, second;
    u32 mode, selected;
    bool active;
};

struct Class_802A9860 : ResidentAction {
    Class_802A9860(Resident*, const ResidentTarget&);
    virtual ~Class_802A9860();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    ResidentTarget target;
};

typedef Class_802A9918 ResidentTargetTurn;
typedef Class_802A98BC ResidentTargetAction;
typedef Class_802A9860 ResidentTargetScript;

#endif
