#ifndef GAME_COLLISION_EDGE_H
#define GAME_COLLISION_EDGE_H

#include "dolphin/mtx.h"

struct CollisionEdge {
    Vec start;
    Vec end;
    Vec direction;
    Vec normal;
    f32 plane;

    void Set(const Vec* from, const Vec* to);
    f32 Distance(const Vec* point) const;
    f32 Project(const Vec* point) const;
    void Push(const Vec* point, Vec* result, f32 amount) const;
};

// The Y component stores the plane offset of a unit XZ normal.
struct LineXZ {
    Vec coefficients;

    void SetLine(const Vec* a, const Vec* b);
    f32 DistanceXZ(const Vec* point) const;
};

// Both polygons must be convex and their vertices in boundary order.
bool OverlapXZ(const Vec* a, u32 n, const Vec* b, u32 m);
bool PushOutsideXZ(const Vec* point, const Vec* center, Vec* result, f32 radius);
bool DeflectXZ(const Vec* from, const Vec* to, const Vec* center, Vec* result, f32 radius);
bool IntersectLinesXZ(Vec* hit, const Vec* a, const Vec* directionA, const Vec* b, const Vec* directionB);

#endif
