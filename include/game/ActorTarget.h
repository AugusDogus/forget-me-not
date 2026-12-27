#ifndef GAME_ACTOR_TARGET_H
#define GAME_ACTOR_TARGET_H

#include "dolphin/mtx.h"

// All three actor links share one identity. The area link also stores the transform.
struct ActorIdentity {
    s32 id;
    s32 type;
    s32 group;
};

template <class T> struct GroupList;
struct ItemGroup59;

struct ActorTransform {
    GroupList<ItemGroup59>* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 rangeSquared;
};

template <class T, int count> struct GroupTable {
    GroupList<T> groups[count];

    GroupList<T>* Group(s32 index) {
        return groups + index;
    }

    virtual ~GroupTable() {}
};

#endif
