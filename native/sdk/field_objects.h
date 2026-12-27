#pragma once

#include "game/MapObject.h"

struct VisibilityObject {
    VisibilityObject();
    ~VisibilityObject();

    Vec center;
    f32 radius, height;
    u32 cells[4];
    u32 count;
    f32 distance;
};

// EraseFade is a pair of words in the fade routines. No virtual operation
// is performed through this embedded state.
struct ObjectId {
    u32 field00;
    s32 level;

    ObjectId() : field00(0), level(-1) {}
};

// Visibility and collision share this array. MapObject contains native
// list links, so its size and the stride of the whole record change together.
struct CollisionItem {
    CollisionItem();
    ~CollisionItem();

    ObjectId id;
    MapObject object;
    s32 condition;
    VisibilityObject visibility;
};
