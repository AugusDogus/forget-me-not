#ifndef GAME_ROOM_FACILITY_H
#define GAME_ROOM_FACILITY_H

#include "game/Task.h"
#include "dolphin/mtx.h"

struct GplInstance;
struct GplResource;

#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/RoomPiece.h"
struct ChoiceMenu;
struct QuantityMenu;

// Use the main executable's actor base and its virtual ActorId. In particular,
// the native base constructor takes an extra virtual table argument.
struct FacilityObjectBase : PositionedActor, ListNode<FacilityObjectBase> {
    FacilityObjectBase(s32 id) : PositionedActor(id, 6, 0), ListNode<FacilityObjectBase>(this) {}
    virtual ~FacilityObjectBase();
};
#else
struct FacilityBase {
    virtual ~FacilityBase() {}

    virtual s32 Handle(void*);
};

struct FacilityInterface : FacilityBase {
    FacilityInterface() : id(-1), group(-1), index(-1) {}

    virtual ~FacilityInterface() {}

    virtual void Describe(void*);
    s32 id, group, index;
};

// The three links share the facility's virtual base.
template <int Index>
struct FacilityNode : ListNode<FacilityNode<Index> >, virtual FacilityInterface {
    virtual ~FacilityNode();
};

struct PositionedFacilityNode : FacilityNode<2> {
    u8 field18[4];
    Vec position;
    Vec direction;
    s32 field34;
    f32 facingCosine;
    f32 distanceSquared;
};

struct FacilityLinks : FacilityNode<0>, FacilityNode<1>, PositionedFacilityNode {
    FacilityLinks(s32 id, s32 kind, s32 flags);
    virtual ~FacilityLinks();
};

struct FacilityObjectBase : FacilityLinks, ListNode<FacilityObjectBase> {
    FacilityObjectBase(s32 id) : FacilityLinks(id, 6, 0), ListNode<FacilityObjectBase>(this) {}

    virtual ~FacilityObjectBase();
};
#endif

#ifdef AWL_HOST
typedef GplResource* FacilityDisplayResource;
#else
typedef s32 FacilityDisplayResource;
#endif

struct FacilityObject : FacilityObjectBase, Task {
    FacilityObject(s32 id, s32 kind, Vec* position, const Vec* direction, void* actor, FacilityDisplayResource flags,
                   f32 distance, f32 angle);
    virtual ~FacilityObject();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Handle(void*);
    virtual void Describe(void*);
#ifdef AWL_HOST
    s32 Receive(ItemMessage* event);
    void GetTarget(TargetId* target) { Describe(target); }
#endif
    s32 kind;
    s32 state;
#ifdef AWL_HOST
    union {
        GplInstance* display;
        Task* television;
        ChoiceMenu* menu;
    };
    union {
        Task* fieldDC;
        QuantityMenu* quantity;
    };
#else
    GplInstance* display;
    s32 fieldDC;
#endif
    s32 fieldE0;
    Vec first;
    Vec second;
#ifdef AWL_HOST
    RoomPiece* actor;
#else
    void* actor;
#endif
    FacilityDisplayResource flags;
    s32 message;
#ifdef AWL_HOST
    union {
        s32 item;
        u32 selection;
    };
#else
    s32 item;
#endif
};

#endif
