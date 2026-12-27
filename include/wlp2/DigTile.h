#ifndef WLP2_DIG_TILE_H
#define WLP2_DIG_TILE_H

#include "game/Directions.h"
#include "game/List.h"

extern "C" {
double cos(double);
extern const f32 lbl_80349E88;
extern const f32 lbl_80349E8C;
}

struct StateEvent;

#ifdef AWL_HOST
#include "wlp2/states/DigGroundStates.h"

struct DigTile : DigGroundStates {
    DigTile();
    virtual ~DigTile();
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
};

struct DigGroundManager;
extern "C" DigGroundManager* gDigGroundManager;

struct DigGroundManager : Task, Singleton<DigGroundManager, &gDigGroundManager> {
    DigGroundManager();
    ~DigGroundManager();
    s32 BeginUpdate(u32);
    s32 Draw(u32);

    s32 count;
    s32 chapter;
    DigTile* tiles;
};
#else
struct DigInteraction {
    virtual ~DigInteraction() {}

    virtual s32 Interact(StateEvent*) {
        return 0;
    }
};

struct DigInteractionIds : DigInteraction {
    DigInteractionIds() {
        ids[0] = -1;
        ids[1] = -1;
        ids[2] = -1;
    }

    virtual ~DigInteractionIds() {}

    virtual void GetIds(s32* out) {
        out[0] = -1;
        out[1] = -1;
    }
    s32 ids[3];
};

template <int Index>
struct DigObjectLink : ListNode<DigObjectLink<Index> >, virtual DigInteractionIds {
    explicit DigObjectLink(s32 id) : ListNode<DigObjectLink<Index> >(this) {
        ids[Index] = id;
    }

    virtual ~DigObjectLink();
};

template <> struct DigObjectLink<2> : ListNode<DigObjectLink<2> >, virtual DigInteractionIds {
    explicit DigObjectLink(s32 id)
        : ListNode<DigObjectLink<2> >(this), flags(0), position(origin), heading(origin), kind(0),
          facing(cos(lbl_80349E88)), radiusSquared(lbl_80349E8C * lbl_80349E8C) {
        ids[2] = id;
    }

    virtual ~DigObjectLink();

    u32 flags;
    Vec position;
    Vec heading;
    s32 kind;
    f32 facing;
    f32 radiusSquared;
};

struct DigMapObject : DigObjectLink<0>, DigObjectLink<1>, DigObjectLink<2> {
    DigMapObject(s32 first, s32 second, s32 third);
    virtual ~DigMapObject();
};

struct DigGroundObject : DigMapObject {
    DigGroundObject();
    virtual ~DigGroundObject();
};

struct DigTile : DigGroundObject {
    DigTile();
    virtual ~DigTile();
    virtual s32 Interact(StateEvent* event);
    virtual void GetIds(s32* out);

    u8 field70[0xC];
    void* object;
    s32 state;
    s32 index;
    u8 active;
};
#endif

#endif
