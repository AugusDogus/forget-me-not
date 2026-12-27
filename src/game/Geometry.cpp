#include "game/Geometry.h"

Bounds::Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Set(x1, y1, z1, x2, y2, z2);
}

static inline void Sort(f32& lo, f32& hi) {
    if (lo > hi) {
        f32 tmp = lo;
        lo = hi;
        hi = tmp;
    }
}

void Bounds::Set(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Sort(x1, x2);
    Sort(y1, y2);
    Sort(z1, z2);
    Vec half;
    half.x = (x2 - x1) / 2.0f;
    half.y = (y2 - y1) / 2.0f;
    half.z = (z2 - z1) / 2.0f;
    Vec mid;
    mid.x = x1 + half.x;
    mid.y = y1 + half.y;
    mid.z = z1 + half.z;
    center.x = mid.x;
    center.y = mid.y;
    center.z = mid.z;
    radius = PSVECMag(&half);
    height = 2.0f * half.y;
    half.y = 0.0f;
    radiusXZ = PSVECMag(&half);
}

void Bounds::Transform(const Mtx m) {
    Vec edge = {0.0f, 0.0f, 0.0f};
    edge.x = radius;
    PSVECAdd(&center, &edge, &edge);
    PSMTXMultVec(m, &center, &center);
    PSMTXMultVec(m, &edge, &edge);
    radius = PSVECDistance(&center, &edge);
}

struct VecXZ {
    f32 x, z;
};

static inline f32 CrossXZ(const VecXZ& first, const VecXZ& second) {
    return first.z * second.x - first.x * second.z;
}

void ClosestPointXZ(Vec* result, Vec* a, Vec* b, Vec* point) {
    VecXZ edge;
    edge.x = b->x - a->x;
    edge.z = b->z - a->z;
    VecXZ offset;
    offset.x = point->x - a->x;
    offset.z = point->z - a->z;
    f32 dot = edge.x * offset.x + edge.z * offset.z;
    f32 lengthSq = edge.x * edge.x + edge.z * edge.z;
    if (0.0f != lengthSq) {
        f32 t = dot / lengthSq;
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        result->x = a->x + edge.x * t;
        result->z = a->z + edge.z * t;
    } else {
        result->x = a->x;
        result->y = a->y;
        result->z = a->z;
    }
}

void ProjectPointXZ(Vec* result, Vec* a, Vec* b, Vec* point) {
    VecXZ edge;
    edge.x = b->x - a->x;
    edge.z = b->z - a->z;
    VecXZ offset;
    offset.x = point->x - a->x;
    offset.z = point->z - a->z;
    f32 dot = edge.x * offset.x + edge.z * offset.z;
    f32 lengthSq = edge.x * edge.x + edge.z * edge.z;
    if (0.0f != lengthSq) {
        f32 t = dot / lengthSq;
        result->x = a->x + edge.x * t;
        result->z = a->z + edge.z * t;
    } else {
        result->x = a->x;
        result->y = a->y;
        result->z = a->z;
    }
}

// Each edge includes its start and excludes its end. A vertex can only hit once.
bool IntersectXZ(Vec* hit, Vec* a, Vec* b, Vec* c, Vec* d) {
    VecXZ edge;
    edge.x = b->x - a->x;
    edge.z = b->z - a->z;
    VecXZ other;
    other.x = d->x - c->x;
    other.z = d->z - c->z;
    VecXZ offset;
    offset.x = c->x - a->x;
    offset.z = c->z - a->z;
    f32 det = CrossXZ(edge, other);
    if (0.0f == det) {
        return false;
    }
    f32 t = CrossXZ(offset, other) / det;
    if (t < 0.0f || t >= 1.0f) {
        return false;
    }
    f32 u = CrossXZ(offset, edge) / det;
    if (u < 0.0f || u >= 1.0f) {
        return false;
    }
    if (hit) {
        hit->x = a->x + edge.x * t;
        hit->z = a->z + edge.z * t;
    }
    return true;
}

bool CrossesAbove(Vec* a, Vec* b, Vec* c, Vec* d) {
    VecXZ edge;
    edge.x = b->x - a->x;
    edge.z = b->z - a->z;
    VecXZ other;
    other.x = d->x - c->x;
    other.z = d->z - c->z;
    VecXZ offset;
    offset.x = c->x - a->x;
    offset.z = c->z - a->z;
    f32 det = CrossXZ(edge, other);
    if (0.0f == det) {
        return false;
    }
    f32 t = CrossXZ(offset, other) / det;
    if (t < 0.0f || t >= 1.0f) {
        return false;
    }
    f32 u = CrossXZ(offset, edge) / det;
    if (u < 0.0f || u >= 1.0f) {
        return false;
    }
    return !(a->y + t * (b->y - a->y) <= c->y + u * (d->y - c->y));
}

f32 TriangleHeight(const Vec* vertices, const Vec* point) {
    const Vec& a = vertices[0];
    const Vec& b = vertices[1];
    const Vec& c = vertices[2];
    f32 x1 = a.x - b.x;
    f32 y1 = a.y - b.y;
    f32 z1 = a.z - b.z;
    f32 x2 = b.x - c.x;
    f32 y2 = b.y - c.y;
    f32 z2 = b.z - c.z;
    const f32 nx = y1 * z2 - z1 * y2;
    const f32 ny = z1 * x2 - x1 * z2;
    const f32 nz = x1 * y2 - y1 * x2;
    f32 dx = a.x - point->x;
    f32 dz = a.z - point->z;
    return a.y + (dx * nx + dz * nz) / ny;
}

bool InsideTriangleXZ(const Vec* vertices, const Vec* point) {
    f32 ax = vertices[0].x - point->x;
    f32 az = vertices[0].z - point->z;
    f32 bx = vertices[1].x - point->x;
    f32 bz = vertices[1].z - point->z;
    f32 cx = vertices[2].x - point->x;
    f32 cz = vertices[2].z - point->z;
    f32 first = bx * cz - bz * cx;
    f32 second = cx * az - cz * ax;
    f32 third = ax * bz - az * bx;
    if ((first >= 0.0f && second >= 0.0f && third >= 0.0f) ||
        (first <= 0.0f && second <= 0.0f && third <= 0.0f)) {
        return true;
    }
    return false;
}
