#ifndef GAME_GEOMETRY_H
#define GAME_GEOMETRY_H

#include "dolphin/mtx.h"

struct Bounds {
    Vec center;
    f32 radius;
    f32 height;
    f32 radiusXZ;

    Bounds() {}
    Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2);
    void Set(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2);
    void Transform(const Mtx m);
};

// XZ operations leave the output height alone, except on a zero-length line.
void ClosestPointXZ(Vec* result, Vec* a, Vec* b, Vec* point);
void ProjectPointXZ(Vec* result, Vec* a, Vec* b, Vec* point);
bool IntersectXZ(Vec* hit, Vec* a, Vec* b, Vec* c, Vec* d);
bool CrossesAbove(Vec* a, Vec* b, Vec* c, Vec* d);
f32 TriangleHeight(const Vec* vertices, const Vec* point);
bool InsideTriangleXZ(const Vec* vertices, const Vec* point);

#endif
