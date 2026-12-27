#include "game/CollisionEdge.h"
#include "game/VectorMath.h"

static inline f32 Cross(const Vec& a, const Vec& b) {
    return a.z * b.x - a.x * b.z;
}

static inline bool SameSide(f32 a, f32 b) {
    return a * b >= 0.0f;
}

static inline f32 EdgeSide(f32 x, f32 z, const Vec& point, f32 dx, f32 dz) {
    return dz * (point.x - x) - dx * (point.z - z);
}

// All vertices outside one oriented edge imply a separating axis.
// Touching that edge counts as inside.
static inline int ClassifyVertices(const Vec* outline, u32 n, u32 i, const Vec* other, u32 count) {
    const Vec& origin = outline[i];
    Vec base;
    base.x = origin.x;
    base.z = origin.z;
    const Vec& end = outline[(i + 1) % n];
    const Vec& next = outline[(i + 2) % n];
    f32 dz, dx;
    dx = end.x - base.x;
    dz = end.z - base.z;
    Vec toNext;
    toNext.x = next.x - base.x;
    toNext.z = next.z - base.z;
    f32 side = dz * toNext.x - dx * toNext.z;
    u32 inside = 0;
    u32 outside = 0;
    for (u32 j = 0; j < count; ++j) {
        if (SameSide(EdgeSide(base.x, base.z, other[j], dx, dz), side)) {
            ++inside;
        }
        if (!SameSide(EdgeSide(base.x, base.z, other[j], dx, dz), side)) {
            ++outside;
        }
        if (inside && outside) {
            return 0;
        }
    }
    return inside ? 1 : -1;
}

bool OverlapXZ(const Vec* a, u32 n, const Vec* b, u32 m) {
    for (u32 i = 0; i < n; ++i) {
        if (ClassifyVertices(a, n, i, b, m) < 0) {
            return false;
        }
    }
    for (u32 i = 0; i < m; ++i) {
        if (ClassifyVertices(b, m, i, a, n) < 0) {
            return false;
        }
    }
    return true;
}

bool PushOutsideXZ(const Vec* point, const Vec* center, Vec* result, f32 radius) {
    Vec d;
    d.x = point->x - center->x;
    d.z = point->z - center->z;
    f32 length = SquareRoot(d.x * d.x + d.z * d.z);
    if (length >= radius) {
        return false;
    }
    if (0.0f == length) {
        static const Vec forward = {0.0f, 0.0f, 1.0f};
        d.x = forward.x * (radius + 0.01f);
        d.z = forward.z * (radius + 0.01f);
    } else {
        f32 factor = (radius + 0.01f) / length;
        d.x *= factor;
        d.z *= factor;
    }
    result->x = center->x + d.x;
    result->z = center->z + d.z;
    return true;
}

bool DeflectXZ(const Vec* from, const Vec* to, const Vec* center, Vec* result, f32 radius) {
    Vec d;
    d.x = to->x - center->x;
    d.z = to->z - center->z;
    f32 distance = SquareRoot(d.x * d.x + d.z * d.z);
    if (distance >= radius) {
        result->x = to->x;
        result->y = to->y;
        result->z = to->z;
        return false;
    }
    Vec direction, normal;
    direction.x = to->x - from->x;
    direction.z = to->z - from->z;
    direction.y = 0.0f;
    if (direction.z * d.x - direction.x * d.z < 0.0f) {
        Vec up = {0.0f, 1.0f, 0.0f};
        PSVECCrossProduct(&direction, &up, &normal);
    } else {
        Vec down = {0.0f, -1.0f, 0.0f};
        PSVECCrossProduct(&direction, &down, &normal);
    }
    if (0.0f == normal.x && 0.0f == normal.z) {
        normal.x = 0.01f;
    }
    PSVECNormalize(&normal, &normal);
    f32 amount = 0.05f * (radius - distance);
    d.x = normal.x * amount;
    d.z = normal.z * amount;
    result->x = to->x + d.x;
    result->z = to->z + d.z;
    return true;
}

void CollisionEdge::Set(const Vec* from, const Vec* to) {
    const Vec down = {0.0f, -1.0f, 0.0f};
    CopyVector(&start, from);
    CopyVector(&end, to);
    direction.x = end.x - start.x;
    direction.z = end.z - start.z;
    direction.y = 0.0f;
    PSVECCrossProduct(&direction, &down, &normal);
    f32 length = PSVECMag(&normal);
    if (0.0f != length) {
        PSVECScale(&normal, &normal, 1.0f / length);
    } else {
        PSVECScale(&normal, &normal, 0.0f);
    }
    plane = PSVECDotProduct(&start, &normal);
}

f32 CollisionEdge::Distance(const Vec* point) const {
    return PSVECDotProduct(point, &normal) - plane;
}

f32 CollisionEdge::Project(const Vec* point) const {
    Vec offset;
    offset.x = point->x - start.x;
    offset.z = point->z - start.z;
    offset.y = 0.0f;
    f32 squared = PSVECSquareMag(&direction);
    if (0.0f != squared) {
        return PSVECDotProduct(&offset, &direction) / squared;
    }
    return 0.0f;
}

void CollisionEdge::Push(const Vec* point, Vec* result, f32 amount) const {
    Vec offset;
    PSVECScale(&normal, &offset, amount);
    PSVECAdd(point, &offset, result);
}

bool IntersectLinesXZ(Vec* hit, const Vec* a, const Vec* directionA, const Vec* b, const Vec* directionB) {
    Vec d;
    d.x = b->x - a->x;
    d.z = b->z - a->z;
    f32 det = Cross(*directionA, *directionB);
    if (0.0f == det) {
        return false;
    }
    f32 t = (d.z * directionB->x - d.x * directionB->z) / det;
    if (hit) {
        hit->x = a->x + directionA->x * t;
        hit->z = a->z + directionA->z * t;
    }
    return true;
}

void LineXZ::SetLine(const Vec* a, const Vec* b) {
    Vec down = {0.0f, -1.0f, 0.0f};
    Vec edge;
    Vec normal;
    edge.x = b->x - a->x;
    edge.z = b->z - a->z;
    edge.y = 0.0f;
    PSVECCrossProduct(&edge, &down, &normal);
    f32 length = SquareRoot(normal.x * normal.x + normal.z * normal.z);
    if (0.0f != length) {
        f32 factor = 1.0f / length;
        normal.x *= factor;
        normal.z *= factor;
    } else {
        normal.x *= 0.0f;
        normal.z *= 0.0f;
    }
    coefficients.x = normal.x;
    coefficients.y = normal.y;
    coefficients.z = normal.z;
    coefficients.y = a->x * coefficients.x + a->z * coefficients.z;
}

f32 LineXZ::DistanceXZ(const Vec* point) const {
    return point->x * coefficients.x + point->z * coefficients.z - coefficients.y;
}
