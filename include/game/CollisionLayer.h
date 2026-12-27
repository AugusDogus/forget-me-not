#ifndef GAME_COLLISION_LAYER_H
#define GAME_COLLISION_LAYER_H

#include "game/Collision.h"

struct CollisionLayer {
    CollisionLayer() : data(0) {}
    void Select(CollisionRecord* record, const Vec* point);
    f32 Height(Vec* point);
    bool Contains(const Vec* point, u32 mask);
    bool Constrain(Vec* result, const Vec* from, const Vec* to, bool followGround, f32 radius);
    bool Move(Vec* result, const Vec* from, const Vec* to, u32 mask, u32 flags, f32 radius);

    CollisionFile* data;
};

#endif
