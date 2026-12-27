#include "game/CollisionEdge.h"
#include "game/Directions.h"
#include "game/Geometry.h"
#include "game/Memory.h"
#include "game/VectorMath.h"

void* operator new(size_t, void*);

struct WaypointPath;

#ifdef AWL_HOST
typedef const Vec PathPoint;
#else
typedef Vec PathPoint;
#endif

struct PathCursor {
    virtual ~PathCursor();
    virtual void Start(Vec* position) = 0;
    virtual Vec Step(Vec* position) = 0;
    virtual bool Finished(Vec* position) = 0;
    virtual bool Snap() = 0;

    explicit PathCursor(WaypointPath* owner) : path(owner), index(0), heading(unitZ) {}

    WaypointPath* path;
    u32 index;
    Vec heading;

    PathPoint* Target() const;
    void SkipReached(const Vec* position);
    bool AtLast() const;
    void Aim(const Vec& from, const Vec& to);
};

struct StraightCursor : PathCursor {
    explicit StraightCursor(WaypointPath* owner);
    void Start(Vec* position);
    Vec Step(Vec* position);
    bool Finished(Vec* position);
    bool Snap();
    void UpdateHeading(Vec* position);
};

struct CurvedCursor : PathCursor {
    explicit CurvedCursor(WaypointPath* owner);
    void Start(Vec* position);
    Vec Step(Vec* position);
    bool Finished(Vec* position);
    bool Snap();
    void Segment(PathPoint** from, PathPoint** to);
    void UpdateHeading(Vec* position);
    bool Reached(Vec* position, Vec* next);
    Vec& NextDirection(Vec& out) const;
    Vec& SegmentDirection(Vec& out) const;

    bool started;
    Vec start;
};

#ifdef AWL_HOST
#include "game/WaypointPath.h"
typedef char CurvedCursorFitsPath[sizeof(CurvedCursor) <= sizeof(((WaypointPath*)0)->storage) ? 1 : -1];
#else
struct WaypointPath {
    virtual ~WaypointPath();
    Vec* points;
    u32 count;
    f32 speed;
    Vec position;
    PathCursor* cursor;
    u8 storage[0x40];
    s32 field60;
    Vec field64;
};
#endif

extern "C" {
void SetWaypointPathMode(WaypointPath*, s32);
WaypointPath* SetWaypointPathRoom(WaypointPath*, s32, const Vec*);
bool HasWaypointData(const WaypointPath*);
bool IsWaypointPathFinished(WaypointPath*);

#ifdef AWL_HOST
Vec* GetWaypointPathPosition(WaypointPath* self) { return &self->position; }

f32 GetWaypointPathSpeed(const WaypointPath* self) { return self->speed; }

u32 GetCurrentWaypointIndex(const WaypointPath* self) { return self->cursor->index; }

const Vec* GetPathCursorHeading(const PathCursor* self) {
    return HasWaypointData(self->path) ? &self->heading : &unitZ;
}
#endif

void ResetWaypointPath(WaypointPath* path) {
    path->points = 0;
    path->count = 0;
    path->position = origin;
    path->speed = 0.0f;
    SetWaypointPathMode(path, 0);
    SetWaypointPathRoom(path, 0, &origin);
}

void SetWaypointPathMode(WaypointPath* path, s32 mode) {
    switch (mode) {
    case 0:
        path->cursor = new (path->storage) StraightCursor(path);
        break;
    case 1:
        path->cursor = new (path->storage) CurvedCursor(path);
        break;
    }
}

void AdvanceWaypointPath(WaypointPath* path, u32 frames) {
    for (u32 i = 0; i < frames; ++i) {
        if (IsWaypointPathFinished(path)) {
            break;
        }
        path->position = path->cursor->Step(&path->position);
    }
}
}

inline PathPoint* PathCursor::Target() const {
    return &path->points[index];
}

inline bool PathCursor::AtLast() const {
    return HasWaypointData(path) && index >= path->count - 1;
}

#ifdef AWL_HOST
extern "C" bool IsPathCursorAtLastWaypoint(const PathCursor* self) {
    return self->AtLast();
}
#endif

static inline bool SameXZ(const Vec& a, const Vec& b) {
    return a.x == b.x && a.z == b.z;
}

inline void PathCursor::SkipReached(const Vec* position) {
#ifdef AWL_HOST
    if (!HasWaypointData(path)) return;
#endif
    while (true) {
        if (index >= path->count - 1) {
            return;
        }
        if (!SameXZ(*Target(), *position)) {
            return;
        }
        ++index;
    }
}

StraightCursor::StraightCursor(WaypointPath* owner) : PathCursor(owner) {}

void StraightCursor::Start(Vec* position) {
    SkipReached(position);
}

CurvedCursor::CurvedCursor(WaypointPath* owner)
    : PathCursor(owner), started(false), start(origin) {}

void CurvedCursor::Start(Vec* position) {
    if (!started) {
        started = true;
        start = *position;
    }
    SkipReached(position);
}

bool CurvedCursor::Snap() {
    Vec closest;
    PathPoint* from;
    PathPoint* to;
    Segment(&from, &to);
#ifdef AWL_HOST
    Vec first = *from, last = *to;
    ClosestPointXZ(&closest, &first, &last, &path->position);
#else
    ClosestPointXZ(&closest, from, to, &path->position);
#endif
    f32 x = closest.x - path->position.x;
    f32 z = closest.z - path->position.z;
    f32 distance = SquareRoot(x * x + z * z);
    if (path->speed >= distance) {
        path->position = closest;
    } else {
        f32 scale = path->speed / distance;
        x *= scale;
        z *= scale;
        Vec& point = path->position;
        point.x += x;
        point.z += z;
    }
    return true;
}

void CurvedCursor::Segment(PathPoint** from, PathPoint** to) {
    if (index == 0) {
        *from = &start;
        *to = Target();
    } else {
        *from = &path->points[index - 1];
        *to = Target();
    }
}

static inline bool NormalizeXZ(Vec& value) {
    f32 length = SquareRoot(value.x * value.x + value.z * value.z);
    if (0.0f == length) {
        return false;
    }
    f32 inverse = 1.0f / length;
    value.x *= inverse;
    value.z *= inverse;
    return true;
}

inline void PathCursor::Aim(const Vec& from, const Vec& to) {
    heading.x = to.x - from.x;
    heading.z = to.z - from.z;
    if (!NormalizeXZ(heading)) {
        heading = unitZ;
    }
}

void StraightCursor::UpdateHeading(Vec* position) {
    Aim(*position, *Target());
}

Vec StraightCursor::Step(Vec* position) {
    // Interpolated steps only define X and Z. Callers sample terrain for Y.
#ifdef AWL_HOST
    Vec next = origin;
#else
    Vec next;
#endif
    PathPoint* target = Target();
    UpdateHeading(position);
    f32 x = target->x - position->x;
    f32 z = target->z - position->z;
    f32 distance = SquareRoot(x * x + z * z);
    if (distance > path->speed) {
        next.x = position->x + heading.x * path->speed;
        next.z = position->z + heading.z * path->speed;
    } else if (index >= path->count - 1) {
        next = *Target();
    } else {
        ++index;
        f32 remaining = path->speed - distance;
        Aim(*target, *Target());
        next.x = target->x + heading.x * remaining;
        next.z = target->z + heading.z * remaining;
    }
    return next;
}

static inline void DifferenceXZ(Vec& out, const Vec& to, const Vec& from) {
    out.x = to.x - from.x;
    out.z = to.z - from.z;
}

static inline void UnitDirection(Vec& out) {
    if (!NormalizeXZ(out)) {
        out = unitZ;
    }
    out.y = 0.0f;
}

inline Vec& CurvedCursor::NextDirection(Vec& out) const {
    if (index >= path->count - 1) {
        if (path->count <= 1) {
            DifferenceXZ(out, path->points[0], start);
        } else {
            DifferenceXZ(out, path->points[path->count - 1], path->points[path->count - 2]);
        }
    } else {
        DifferenceXZ(out, path->points[index + 1], path->points[index]);
    }
    UnitDirection(out);
    return out;
}

inline Vec& CurvedCursor::SegmentDirection(Vec& out) const {
    const Vec* from;
    const Vec* to;
    if (index == 0) {
        from = &start;
        to = Target();
    } else {
        from = &path->points[index - 1];
        to = Target();
    }
    DifferenceXZ(out, *to, *from);
    UnitDirection(out);
    return out;
}

// Skip arc construction for directions within five degrees of parallel.
static const f32 turnLimit = 0.99619472f;

static inline f32 DotXZ(const Vec& a, const Vec& b) {
    return a.x * b.x + a.z * b.z;
}

static inline f32 CrossXZ(const Vec& a, const Vec& b) {
    return a.z * b.x - a.x * b.z;
}

bool CurvedCursor::Reached(Vec*, Vec* next) {
    Vec directions[3];
    Vec& outgoing = directions[0];
    Vec& current = directions[1];
    Vec& direction = directions[2];
    if (index >= path->count - 1) {
        NextDirection(direction);
    } else {
        NextDirection(outgoing);
        SegmentDirection(current);
        f32 dot = DotXZ(outgoing, current);
        f32 x = current.x;
        f32 z = current.z;
        if (-turnLimit < dot && dot < turnLimit) {
            return CrossXZ(outgoing, current) * CrossXZ(outgoing, heading) <= 0.0f;
        }
        direction.x = x;
        direction.y = current.y;
        direction.z = z;
    }
    return DotXZ(direction, *next) >= DotXZ(direction, *Target());
}

static inline Vec& PerpendicularXZ(Vec& out, Vec value) {
    out.x = -value.z;
    out.z = value.x;
    return out;
}

static inline void ScaleXZ(Vec& out, const Vec& value, f32 scale) {
    out.x = value.x * scale;
    out.z = value.z * scale;
}

static inline void OffsetXZ(Vec& out, const Vec& point, const Vec& delta) {
    out.x = point.x + delta.x;
    out.z = point.z + delta.z;
}

void CurvedCursor::UpdateHeading(Vec* position) {
    if (index >= path->count - 1) {
        DifferenceXZ(heading, *Target(), *position);
        if (!NormalizeXZ(heading)) {
            NextDirection(heading);
        }
        heading.y = 0.0f;
        return;
    }
    Vec closest;
    Vec currentValue;
    Vec outgoingValue;
    Vec left;
    Vec right;
    Vec delta;
    Vec tangentValue;
    Vec before;
    Vec after;
    Vec throughBefore;
    Vec throughAfter;
    Vec center;

    // Project onto the four-unit cross section through the waypoint.
    const Vec& current = SegmentDirection(currentValue);
    Vec across;
    PerpendicularXZ(across, current);
    Vec edgeOffset;
    ScaleXZ(edgeOffset, across, 2.0f);
    OffsetXZ(left, *Target(), edgeOffset);
    ScaleXZ(edgeOffset, across, -2.0f);
    OffsetXZ(right, *Target(), edgeOffset);
    ClosestPointXZ(&closest, &left, &right, position);

    if (DotXZ(current, *Target()) - DotXZ(current, *position) >= 0.5f) {
        DifferenceXZ(heading, closest, *position);
        if (!NormalizeXZ(heading)) {
            heading = current;
        }
        heading.y = 0.0f;
        return;
    }

    // Near a bend, intersect the normals to find the center of the turn.
    const Vec& outgoing = NextDirection(outgoingValue);
    f32 dot = DotXZ(outgoing, current);
    Vec currentDir;
    currentDir.x = current.x;
    currentDir.z = current.z;
    Vec outgoingDir;
    outgoingDir.x = outgoing.x;
    outgoingDir.z = outgoing.z;
    if (-turnLimit < dot && dot < turnLimit) {
        ScaleXZ(delta, currentDir, -0.5f);
        OffsetXZ(before, *Target(), delta);
        PerpendicularXZ(throughBefore, current);
        ScaleXZ(delta, outgoingDir, 0.5f);
        OffsetXZ(after, *Target(), delta);
        PerpendicularXZ(throughAfter, outgoing);
        if (IntersectLinesXZ(&center, &before, &throughBefore, &after, &throughAfter)) {
            DifferenceXZ(delta, *position, center);
            Vec& tangent = PerpendicularXZ(tangentValue, delta);
            NormalizeXZ(tangent);
            if (CrossXZ(current, outgoing) >= 0.0f) {
                ScaleXZ(tangent, tangent, -1.0f);
            }
            heading = tangent;
        } else {
            heading = current;
        }
    } else {
        heading = current;
    }
    heading.y = 0.0f;
}

Vec CurvedCursor::Step(Vec* position) {
    Vec result;
    Vec next;
    UpdateHeading(position);
    f32 dx = heading.x * path->speed;
    f32 z = heading.z * path->speed;
    f32 x = position->x + dx;
    z = position->z + z;
    next.z = z;
    next.x = x;
    if (!Reached(position, &next)) {
        result = next;
    } else if (AtLast()) {
        result = *Target();
    } else {
        result = next;
        ++index;
    }
    result.y = 0.0f;
    return result;
}

inline PathCursor::~PathCursor() {}
WaypointPath::~WaypointPath() {}
