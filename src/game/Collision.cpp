#include "game/Collision.h"
#include "game/Geometry.h"
#include "game/CollisionEdge.h"
#include "game/VectorMath.h"

struct CollisionHandler {
    virtual u32 FaceCount() = 0;
    virtual bool Locate(const Vec*, Vec*, u32*) = 0;
    virtual void Triangle(u32, Vec*) = 0;
    virtual bool Intersect(Vec*, Vec*, Vec*, u32*) = 0;
    virtual bool Nearest(Vec*, Vec*, Vec*, u32*) = 0;
    virtual bool MoveEdge(const Vec*, const Vec*, Vec*, u32, u32*, f32) = 0;
    virtual bool MoveVertex(const Vec*, const Vec*, Vec*, u32, f32) = 0;
    virtual f32 Distance(Vec*, u32) = 0;
    virtual void Bounds(Vec*, u32) = 0;
    virtual bool Adjust(Vec*, Vec*, Vec*, u32, u32*, f32) = 0;
    virtual bool Edge(const Vec*, const Vec*, Vec*, u32, u32*, f32) = 0;
    virtual bool Vertex(const Vec*, const Vec*, Vec*, u32, f32) = 0;
};

template <class T>
struct SurfaceQuery : CollisionHandler {
    // The game shares one cursor per vertex format. Prepare selects the
    // active leaf and Begin rewinds its face stream for each query.
    static T* vertices;
    static u32 count;
    static f32 factor;
    static u16* first;
    static u16* cursor;

    static void ReadVertex(Vec* out);
    static void Read(Vec* out);

    static u32 Begin() {
        cursor = first;
        return count;
    }

    virtual u32 FaceCount();
    virtual bool Locate(const Vec*, Vec*, u32*);
    virtual void Triangle(u32, Vec*);
    virtual bool Intersect(Vec*, Vec*, Vec*, u32*);
    virtual bool Nearest(Vec*, Vec*, Vec*, u32*);
    virtual bool MoveEdge(const Vec*, const Vec*, Vec*, u32, u32*, f32);
    virtual bool MoveVertex(const Vec*, const Vec*, Vec*, u32, f32);
    virtual f32 Distance(Vec*, u32);
    virtual void Bounds(Vec*, u32);
    virtual bool Adjust(Vec*, Vec*, Vec*, u32, u32*, f32);
    virtual bool Edge(const Vec*, const Vec*, Vec*, u32, u32*, f32);
    virtual bool Vertex(const Vec*, const Vec*, Vec*, u32, f32);
};

template <class T> T* SurfaceQuery<T>::vertices;
template <class T> u32 SurfaceQuery<T>::count;
template <class T> f32 SurfaceQuery<T>::factor;
template <class T> u16* SurfaceQuery<T>::first;
template <class T> u16* SurfaceQuery<T>::cursor;

SurfaceQuery<f32> floatHandler;
SurfaceQuery<s16> packedHandler;

CollisionRecord missingCollision;

// Unmarked faces apply to every mask. Bit 16 includes every surface.
static inline bool AcceptSurface(u32 flags, u32 mask) {
    return (mask & CollisionRecord::AllSurfaces) || (flags & mask) || flags == 0;
}

bool CollisionRecord::Locate(const Vec* point, Vec* triangle, u32* flags) {
    Prepare();
    return handler->Locate(point, triangle, flags);
}

bool CollisionRecord::Locate(const Vec* point, Vec* triangle) {
    u32 flags;
    Prepare();
    return handler->Locate(point, triangle, &flags);
}

u32 CollisionRecord::FaceCount() {
    Prepare();
    return handler->FaceCount();
}

void CollisionRecord::Triangle(u32 index, Vec* triangle) {
    Prepare();
    handler->Triangle(index, triangle);
}

bool CollisionRecord::Intersect(Vec* from, Vec* to, Vec* triangle, u32* flags) {
    Prepare();
    return handler->Intersect(from, to, triangle, flags);
}

bool CollisionRecord::Nearest(Vec* point, Vec* triangle, u32* flags) {
    Vec nearest;
    Prepare();
    return handler->Nearest(point, &nearest, triangle, flags);
}

bool CollisionRecord::NearestHeight(Vec* result, Vec* point) {
    Vec triangle[3];
    u32 flags;
    Prepare();
    if (!handler->Nearest(point, result, triangle, &flags)) {
        CopyVector(result, point);
        return false;
    }
    result->y = TriangleHeight(triangle, result);
    return true;
}

bool CollisionRecord::Move(const Vec* from, const Vec* to, Vec* result, u32 mask, u32 flags, u32* contact, f32 radius) {
    Vec triangle[3];
    Vec candidate;
    u32 surface;
    // An object can block motion or let the actor leave when already inside.
    if (flags & 6) {
        Prepare();
        if (handler->Locate(from, triangle, &surface) && (u8)AcceptSurface(surface, mask)) {
            if (flags & 2) {
                CopyVector(result, from);
                return true;
            }
            CopyVector(result, to);
            return false;
        }
    }
    Prepare();
    bool hit = false;
    // Both checks adjust the candidate. Only the initial edge can report flags.
    hit |= handler->MoveEdge(from, to, &candidate, mask, contact, radius);
    hit |= handler->MoveVertex(from, &candidate, result, mask, radius);
    if (hit) {
        if (!(flags & 1)) {
            bool retry = false;
            CopyVector(&candidate, result);
            retry |= handler->MoveEdge(from, &candidate, result, mask, 0, radius);
            CopyVector(&candidate, result);
            retry |= handler->MoveVertex(from, &candidate, result, mask, radius);
            if (retry) {
                bool third = false;
                CopyVector(&candidate, result);
                third |= handler->MoveEdge(from, &candidate, result, mask, 0, radius);
                CopyVector(&candidate, result);
                third |= handler->MoveVertex(from, &candidate, result, mask, radius);
                if (third) {
                    CopyVector(result, from);
                }
            }
        } else {
            CopyVector(result, from);
        }
    }
    return hit;
}

bool CollisionRecord::MoveTransformed(Vec* result, const Vec* from, const Vec* to, u32 mask, u32 flags, const Mtx world, const Mtx inverse, u32* contact, f32 movingRadius) {
    Vec start, end, moved;
    Vec point;
    Vec distance;
    CopyVector(&point, from);
    point.y = 0.0f;
    PSMTXMultVec(inverse, &point, &start);
    CopyVector(&point, to);
    point.y = 0.0f;
    PSMTXMultVec(inverse, &point, &end);
    PSVECSubtract(&center, &end, &distance);
    distance.y = 0.0f;
    if (PSVECMag(&distance) - (radius + movingRadius) > 0.0f) {
        CopyVector(result, to);
        return false;
    }
    if (!Move(&start, &end, &moved, mask, flags, contact, movingRadius)) {
        CopyVector(result, to);
        return false;
    }
    moved.y = 0.0f;
    PSMTXMultVec(world, &moved, result);
    return true;
}

void CollisionRecord::SetSphere() {
    f32 lx, ly, lz, hx, hy, hz;
    switch (type) {
    case 0: {
        FloatNode* data = static_cast<FloatNode*>(node);
        lx = data->min[0] * scale;
        ly = data->min[1] * scale;
        lz = data->min[2] * scale;
        hx = data->max[0] * scale;
        hy = data->max[1] * scale;
        hz = data->max[2] * scale;
        break;
    }
    case 1: {
        PackedNode* data = static_cast<PackedNode*>(node);
        lx = data->min[0] * scale;
        ly = data->min[1] * scale;
        lz = data->min[2] * scale;
        hx = data->max[0] * scale;
        hy = data->max[1] * scale;
        hz = data->max[2] * scale;
        break;
    }
    case 2:
#ifndef __MWERKS__
    // Invalid formats never reach retail callers. Treat them as empty on the host.
    default:
#endif
        lx = ly = lz = hx = hy = hz = 0.0f;
        break;
    }
    Vec extent;
    f32 mx, my, mz;
    mx = (lx + hx) / 2.0f;
    my = (ly + hy) / 2.0f;
    mz = (lz + hz) / 2.0f;
    extent.x = mx - lx;
    extent.y = my - ly;
    extent.z = mz - lz;
    center.x = mx;
    center.y = my;
    center.z = mz;
    radius = PSVECMag(&extent);
}

void CollisionRecord::Bounds(Vec* result, u32 mask) {
    Prepare();
    handler->Bounds(result, mask);
}

f32 CollisionRecord::Distance(Vec* point, u32 mask) {
    Prepare();
    return handler->Distance(point, mask);
}

bool CollisionRecord::Adjust(Vec* result, Vec* from, Vec* to, f32 radius) {
    Prepare();
    return handler->Adjust(from, to, result, AllSurfaces, 0, radius);
}

bool CollisionRecord::Slide(Vec* result, const Vec* from, const Vec* to, f32 radius) {
    Prepare();
    Vec candidate = *to;
    u32 contact;
    bool hit = false;
    // Try up to three passes before reverting to the start position.
    hit |= handler->Edge(from, &candidate, &candidate, AllSurfaces, &contact, radius);
    hit |= handler->Vertex(from, &candidate, &candidate, AllSurfaces, radius);
    if (hit) {
        bool retry = false;
        retry |= handler->Edge(from, &candidate, &candidate, AllSurfaces, 0, radius);
        retry |= handler->Vertex(from, &candidate, &candidate, AllSurfaces, radius);
        if (retry) {
            bool third = false;
            third |= handler->Edge(from, &candidate, &candidate, AllSurfaces, 0, radius);
            third |= handler->Vertex(from, &candidate, &candidate, AllSurfaces, radius);
            if (third) {
                CopyVector(&candidate, from);
            }
        }
    }
    CopyVector(result, &candidate);
    return hit;
}

void CollisionRecord::Prepare() {
    switch (type) {
    case 2:
        break;
    case 0: {
        handler = &floatHandler;
        FloatNode* data = static_cast<FloatNode*>(node);
        f32 factor = scale;
        SurfaceQuery<f32>::vertices = data->vertices;
        SurfaceQuery<f32>::first = SurfaceQuery<f32>::cursor = data->faces;
        SurfaceQuery<f32>::count = data->faceCount;
        SurfaceQuery<f32>::factor = factor;
        return;
    }
    case 1: {
        handler = &packedHandler;
        PackedNode* data = static_cast<PackedNode*>(node);
        f32 factor = scale;
        SurfaceQuery<s16>::vertices = data->vertices;
        SurfaceQuery<s16>::first = SurfaceQuery<s16>::cursor = data->faces;
        SurfaceQuery<s16>::count = data->faceCount;
        SurfaceQuery<s16>::factor = factor;
        return;
    }
    }
    handler = &floatHandler;
    SurfaceQuery<f32>::vertices = 0;
    SurfaceQuery<f32>::first = SurfaceQuery<f32>::cursor = 0;
    SurfaceQuery<f32>::count = 0;
    SurfaceQuery<f32>::factor = 1.0f;
}

void CollisionFile::Relocate() {
    if (marker != 0xFFFFFFFF) {
        marker = 0xFFFFFFFF;
        void* root = Root();
        switch (type) {
        case 0:
            static_cast<FloatNode*>(root)->Relocate(this);
            break;
        case 1:
            static_cast<PackedNode*>(root)->Relocate(this);
            break;
        }
    }
}

void* CollisionFile::Root() {
    return this + 1;
}

void CollisionFile::Select(const Vec* point, CollisionRecord* result) {
    switch (type) {
    case 0:
        result->Select(point, static_cast<FloatNode*>(Root()), 1.0f);
        break;
    case 1:
        result->Select(point, static_cast<PackedNode*>(Root()), 1.0f / (1 << shift));
        break;
    }
    result->type = type;
    result->flag = flag != 0;
}

CollisionRecord* CollisionRecord::Fallback() {
    missingCollision.type = 2;
    return &missingCollision;
}

// The four children are relative to the file. The three payloads are
// relative to this node, including the offsets in an internal node.
template <class T>
void CollisionNode<T>::FixPointers(void* base) {
    const unsigned long file = reinterpret_cast<unsigned long>(base);
    const unsigned long local = reinterpret_cast<unsigned long>(this);
    if (children[0]) {
        children[0] = reinterpret_cast<CollisionNode*>(reinterpret_cast<unsigned long>(children[0]) + file);
        children[1] = reinterpret_cast<CollisionNode*>(reinterpret_cast<unsigned long>(children[1]) + file);
        children[2] = reinterpret_cast<CollisionNode*>(reinterpret_cast<unsigned long>(children[2]) + file);
        children[3] = reinterpret_cast<CollisionNode*>(reinterpret_cast<unsigned long>(children[3]) + file);
    }
    faces = reinterpret_cast<u16*>(reinterpret_cast<unsigned long>(faces) + local);
    vertices = reinterpret_cast<T*>(reinterpret_cast<unsigned long>(vertices) + local);
    extraData = reinterpret_cast<void*>(reinterpret_cast<unsigned long>(extraData) + local);
}

template <class T>
inline bool CollisionNode<T>::HasChildren() const {
    bool value = children[0] != 0;
    return value;
}

void CollisionRecord::Select(const Vec* point, PackedNode* node, f32 scale) {
    for (;;) {
        if ((u8)node->HasChildren() == 0) {
            break;
        }
        f32 x = (node->min[0] + node->max[0]) * scale / 2.0f;
        f32 z = (node->min[2] + node->max[2]) * scale / 2.0f;
        if (point->x < x) {
            if (point->z < z) {
                node = node->children[0];
            } else {
                node = node->children[2];
            }
        } else {
            if (point->z < z) {
                node = node->children[1];
            } else {
                node = node->children[3];
            }
        }
    }
    this->node = node;
    this->scale = scale;
}

void CollisionRecord::Select(const Vec* point, FloatNode* node, f32 scale) {
    for (;;) {
        if ((u8)node->HasChildren() == 0) {
            break;
        }
        f32 x = (node->min[0] + node->max[0]) / 2.0f;
        f32 z = (node->min[2] + node->max[2]) / 2.0f;
        if (point->x < x) {
            if (point->z < z) {
                node = node->children[0];
            } else {
                node = node->children[2];
            }
        } else {
            if (point->z < z) {
                node = node->children[1];
            } else {
                node = node->children[3];
            }
        }
    }
    this->node = node;
    this->scale = scale;
}

template <class T>
void CollisionNode<T>::Relocate(void* base) {
    FixPointers(base);
    if ((u8)HasChildren() != 0) {
        children[0]->Relocate(base);
        children[1]->Relocate(base);
        children[2]->Relocate(base);
        children[3]->Relocate(base);
    }
}

template struct CollisionNode<s16>;
template struct CollisionNode<f32>;

template <>
inline void SurfaceQuery<f32>::ReadVertex(Vec* out) {
    ++cursor;
    f32* src = vertices + *cursor * 3;
    out->x = src[0];
    out->y = src[1];
    out->z = src[2];
}

template <>
inline void SurfaceQuery<s16>::ReadVertex(Vec* out) {
    ++cursor;
    s16* src = vertices + *cursor * 4;
    out->x = src[0] * factor;
    out->y = src[1] * factor;
    out->z = src[2] * factor;
}

// Each face consists of a flag word and three vertex indices. The next
// flag word is ready when the third vertex has been read.
template <class T>
inline void SurfaceQuery<T>::Read(Vec* out) {
    ReadVertex(&out[0]);
    ReadVertex(&out[1]);
    ReadVertex(&out[2]);
    ++cursor;
}

static inline void CopyTriangle(Vec* out, Vec* triangle) {
    CopyVector(&out[0], &triangle[0]);
    CopyVector(&out[1], &triangle[1]);
    CopyVector(&out[2], &triangle[2]);
}

template <class T>
u32 SurfaceQuery<T>::FaceCount() {
    return count;
}

template <class T>
bool SurfaceQuery<T>::Locate(const Vec* point, Vec* out, u32* flags) {
    Vec triangle[3];
    u32 total = Begin();
    for (u32 i = 0; i < total; ++i) {
        u32 surface = *cursor;
        Read(triangle);
        if (InsideTriangleXZ(triangle, point)) {
            *flags = surface;
            CopyTriangle(out, triangle);
            return true;
        }
    }
    return false;
}

template <class T>
void SurfaceQuery<T>::Triangle(u32 index, Vec* triangle) {
    cursor = first + index * 4;
    Read(triangle);
}

template <class T>
bool SurfaceQuery<T>::Intersect(Vec* from, Vec* to, Vec* out, u32* flags) {
    Vec triangle[3];
    Vec hit;
    u32 total = Begin();
    for (u32 i = 0; i < total; ++i) {
        u32 surface = *cursor;
        Read(triangle);
        for (u32 j = 0; j < 3; ++j) {
            if (IntersectXZ(&hit, &triangle[j], &triangle[(j + 1) % 3], from, to)) {
                *flags = surface;
                CopyTriangle(out, triangle);
                return true;
            }
        }
    }
    return false;
}

static inline f32 DistanceSquaredXZ(const Vec& a, const Vec& b) {
    f32 x = a.x - b.x;
    f32 z = a.z - b.z;
    return x * x + z * z;
}

template <class T>
bool SurfaceQuery<T>::Nearest(Vec* point, Vec* result, Vec* out, u32* flags) {
    Vec triangle[3];
    Vec projected;
    u32 total;
    u32 i;
    bool empty = true;
    f32 best;
    u32 face, edge;
    total = Begin();
    for (i = 0; i < total; ++i) {
        Read(triangle);
        for (u32 j = 0; j < 3; ++j) {
            ClosestPointXZ(&projected, &triangle[j], &triangle[(j + 1) % 3], point);
            f32 distance = DistanceSquaredXZ(projected, *point);
            if (empty || distance < best) {
                best = distance;
                face = i;
                edge = j;
                empty = false;
            }
        }
    }
    if (empty) {
        return false;
    }
    cursor = first + face * 4;
    *flags = *cursor;
    Read(triangle);
    CopyTriangle(out, triangle);
    ClosestPointXZ(result, &triangle[edge], &triangle[(edge + 1) % 3], point);
    return true;
}

template <class T>
bool SurfaceQuery<T>::Adjust(Vec* from, Vec* to, Vec* result, u32, u32*, f32) {
    Vec triangle[3];
    Vec hit;
    u32 total;
    u32 i;
    bool empty = true;
    f32 best;
    u32 face, edge;
    total = Begin();
    for (i = 0; i < total; ++i) {
        Read(triangle);
        for (u32 j = 0; j < 3; ++j) {
            if (IntersectXZ(&hit, &triangle[j], &triangle[(j + 1) % 3], from, to)) {
                f32 distance = DistanceSquaredXZ(hit, *to);
                if (empty || distance < best) {
                    best = distance;
                    face = i;
                    edge = j;
                    empty = false;
                }
            }
        }
    }
    if (empty) {
        CopyVector(result, to);
        return false;
    }
    cursor = first + face * 4;
    Read(triangle);
    ProjectPointXZ(result, &triangle[edge], &triangle[(edge + 1) % 3], to);
    return true;
}

template <class T>
f32 SurfaceQuery<T>::Distance(Vec* point, u32 mask) {
    Vec triangle[3];
    Vec projected;
    u32 flags;
    u32 total, i;
    bool empty = true;
    f32 best;
    if (Locate(point, triangle, &flags)) {
        return 0.0f;
    }
    total = Begin();
    for (i = 0; i < total; ++i) {
        flags = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(flags, mask)) {
            continue;
        }
        for (u32 j = 0; j < 3; ++j) {
            ClosestPointXZ(&projected, &triangle[j], &triangle[(j + 1) % 3], point);
            f32 distance = DistanceSquaredXZ(projected, *point);
            if (empty || distance < best) {
                empty = false;
                best = distance;
            }
        }
    }
    if (empty) {
        return 0.0f;
    }
    return SquareRoot(best);
}

template <class T>
void SurfaceQuery<T>::Bounds(Vec* out, u32 mask) {
    Vec triangle[3];
    Vec low, high;
    u32 i;
    u32 surface;
    bool empty = true;
    u32 total = Begin();
    for (i = 0; i < total; ++i) {
        surface = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(surface, mask)) {
            continue;
        }
        for (u32 j = 0; j < 3; ++j) {
            if (empty) {
                low.x = triangle[j].x;
                low.y = triangle[j].y;
                low.z = triangle[j].z;
                high.x = triangle[j].x;
                high.y = triangle[j].y;
                high.z = triangle[j].z;
                empty = false;
            } else {
                if (triangle[j].x < low.x) low.x = triangle[j].x;
                if (triangle[j].y < low.y) low.y = triangle[j].y;
                if (triangle[j].z < low.z) low.z = triangle[j].z;
                if (triangle[j].x > high.x) high.x = triangle[j].x;
                if (triangle[j].y > high.y) high.y = triangle[j].y;
                if (triangle[j].z > high.z) high.z = triangle[j].z;
            }
        }
    }
    if (empty) {
        out[0].x = out[0].y = out[0].z = out[1].x = out[1].y = out[1].z = 0.0f;
    } else {
        out[0].x = low.x;
        out[0].y = low.y;
        out[0].z = low.z;
        out[1].x = high.x;
        out[1].y = high.y;
        out[1].z = high.z;
    }
}

template <class T>
bool SurfaceQuery<T>::MoveVertex(const Vec*, const Vec* to, Vec* result, u32 mask, f32 radius) {
    Vec triangle[3];
    Vec closest;
    Vec offset;
    Vec delta;
    u32 total;
    u32 i, surface;
    s32 j;
    bool hit = false;
    f32 best;
    total = Begin();
    for (i = 0; i < total; ++i) {
        surface = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(surface, mask)) {
            continue;
        }
        for (j = 0; j < 3; ++j) {
            PSVECSubtract(to, &triangle[j], &delta);
            delta.y = 0.0f;
            f32 distance = PSVECMag(&delta);
            if (distance >= radius) {
                continue;
            }
            if (!hit || distance < best) {
                CopyVector(&closest, &triangle[j]);
                CopyVector(&offset, &delta);
                best = distance;
                hit = true;
            }
        }
    }
    if (!hit) {
        CopyVector(result, to);
        return false;
    }
    if (0.0f != best) {
        f32 epsilon = 0.01f;
        PSVECScale(&offset, &offset, (radius + epsilon) / best);
        PSVECAdd(&closest, &offset, result);
    } else {
        CopyVector(result, to);
    }
    return true;
}

template <class T>
bool SurfaceQuery<T>::Vertex(const Vec*, const Vec* to, Vec* result, u32 mask, f32 radius) {
    Vec triangle[3];
    Vec closest;
    Vec offset;
    Vec delta;
    u32 total;
    u32 i, surface;
    s32 j;
    bool hit = false;
    f32 best;
    total = Begin();
    for (i = 0; i < total; ++i) {
        surface = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(surface, mask)) {
            continue;
        }
        for (j = 0; j < 3; ++j) {
            // Either incident edge can enable a vertex.
            s32 prev = (j + 2) % 3;
            if (!(surface & (1 << (j + 13))) && !(surface & (1 << (prev + 13)))) {
                continue;
            }
            PSVECSubtract(to, &triangle[j], &delta);
            delta.y = 0.0f;
            f32 distance = PSVECMag(&delta);
            if (distance >= radius) {
                continue;
            }
            if (!hit || distance < best) {
                CopyVector(&closest, &triangle[j]);
                CopyVector(&offset, &delta);
                best = distance;
                hit = true;
            }
        }
    }
    if (!hit) {
        CopyVector(result, to);
        return false;
    }
    if (0.0f != best) {
        f32 epsilon = 0.01f;
        PSVECScale(&offset, &offset, (radius + epsilon) / best);
        PSVECAdd(&closest, &offset, result);
    } else {
        CopyVector(result, to);
    }
    return true;
}

template <class T>
bool SurfaceQuery<T>::MoveEdge(const Vec* from, const Vec* to, Vec* result, u32 mask, u32* flags, f32 radius) {
    Vec triangle[3];
    CollisionEdge current;
    CollisionEdge closest;
    u32 total;
    u32 i, surface;
    s32 j;
    bool hit = false;
    f32 best;
    total = Begin();
    for (i = 0; i < total; ++i) {
        surface = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(surface, mask)) {
            continue;
        }
        for (j = 0; j < 3; ++j) {
            s32 next = (j + 1) % 3;
            current.Set(&triangle[j], &triangle[next]);
            if (current.Distance(from) <= 0.0f) {
                continue;
            }
            f32 along = current.Project(to);
            if (along < 0.0f || along >= 1.0f) {
                continue;
            }
            f32 distance = current.Distance(to);
            if (distance >= radius) {
                continue;
            }
            if (!hit || distance < best) {
                closest = current;
                best = distance;
                hit = true;
                if (flags) {
                    *flags = surface;
                }
            }
        }
    }
    if (!hit) {
        CopyVector(result, to);
        return false;
    }
    f32 push = radius - best;
    push += 0.01f;
    closest.Push(to, result, push);
    return true;
}

template <class T>
bool SurfaceQuery<T>::Edge(const Vec* from, const Vec* to, Vec* result, u32 mask, u32* flags, f32 radius) {
    Vec triangle[3];
    CollisionEdge current;
    CollisionEdge closest;
    u32 total;
    u32 i, surface;
    s32 j;
    bool hit = false;
    f32 best;
    total = Begin();
    for (i = 0; i < total; ++i) {
        surface = *cursor;
        Read(triangle);
        if (!(u8)AcceptSurface(surface, mask)) {
            continue;
        }
        for (j = 0; j < 3; ++j) {
            s32 next = (j + 1) % 3;
            if (!(surface & (1 << (j + 13)))) {
                continue;
            }
            // Marked edges face the opposite way to the moving-object edges.
            current.Set(&triangle[next], &triangle[j]);
            if (current.Distance(from) <= 0.0f) {
                continue;
            }
            f32 along = current.Project(to);
            if (along < 0.0f || along >= 1.0f) {
                continue;
            }
            f32 distance = current.Distance(to);
            if (distance >= radius) {
                continue;
            }
            if (!hit || distance < best) {
                closest = current;
                best = distance;
                hit = true;
                if (flags) {
                    *flags = surface;
                }
            }
        }
    }
    if (!hit) {
        CopyVector(result, to);
        return false;
    }
    f32 push = radius - best;
    push += 0.01f;
    closest.Push(to, result, push);
    return true;
}

template struct SurfaceQuery<s16>;
template struct SurfaceQuery<f32>;
