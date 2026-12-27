#include "dolphin/mtx.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/RouteSearch.h"

typedef IdMapController Routes;
typedef PathNode RoutePoint;
typedef PathRecord RouteNode;
extern void (*states8018FC28Table[])(RouteSearch*);

static inline void AppendPathNodeOffset(PathBlocks<u32>* path, const RouteStep& step) {
    path->Append(step.point);
}
#else
extern "C" Vec lbl_8026AB78;

struct RouteKey {
    u32 key;
    u32 offset;
};

struct RouteStep {
    u32 point;
    f32 cost;
};

struct RouteLink {
    u8 bits;

    RouteLink() : bits(0) {}

    int State() const {
        return (bits >> 5) & 7;
    }

    int Index() const {
        return bits & 31;
    }

    void Select() {
        bits |= 0x40;
    }

    void Skip() {
        bits |= 0x60;
    }
};

struct RouteRoot : RouteStep {
    RouteRoot() {
        point = 0;
        cost = 0.0f;
    }
};

struct RouteNode : RouteRoot {
    RouteLink links[8];
};

struct RoutePoint {
    f32 x, z;
    u32 field8;
    u32 count;
    u32 links;

    Vec Position() const {
        Vec v = lbl_8026AB78;
        v.x = x;
        v.z = z;
        return v;
    }
};

struct Routes {
    void* vtable;
    const u8* data;

    u32 PointCount() const {
        return Field<u32>(data, 4);
    }

    u32 KeyCount() const {
        return Field<u32>(data, 12);
    }

    const RouteKey& Key(u32 offset) const {
        u32 off = Field<u32>(data, 24);
        return Field<RouteKey>(data, offset + off);
    }

    const RoutePoint& Point(u32 offset) const {
        return Field<RoutePoint>(data, offset + Field<u32>(data, 16));
    }

    const RouteStep& Link(u32 offset, u32 index) const {
        return Field<RouteStep>(data, index * sizeof(RouteStep) + offset + Field<u32>(data, 20));
    }
};

struct RouteQueue {
    void* vtable;
    u32 field4;
    u32 count;
    u32 fieldC;
    u32 field10;

    u32 Size() const {
        return count;
    }
};

struct RouteSearch {
    void* vtable;
    Routes* routes;
    u32 unknown;
    u32 start;
    u32 goal;
    s32 result;
    s32 phase;
    u32 current;
    u32 last;
    RouteQueue path;
    RouteQueue queues[3];
    RouteQueue visited;

    RouteQueue* Queue(u32 offset) {
        return &queues[(current + offset) % 3];
    }

    void Rotate(u32 n) {
        current += n;
        current %= 3;
    }
};

typedef void (RouteSearch::*RouteAction)();
#endif

extern "C" {
void ClearPathEntries(RouteQueue*);
#ifdef AWL_HOST
void ClearPathNodeOffsetBlocks(PathBlocks<u32>*);
const RouteNode* GetPathEntry(RouteQueue*, u32);
u32 FindPathNodeOffsetIndex(PathBlocks<u32>*, const RouteStep&, u8);
#else
void ClearPathNodeOffsetBlocks(RouteQueue*);
RouteNode* GetPathEntry(RouteQueue*, u32);
u32 FindPathNodeOffsetIndex(RouteQueue*, const RouteStep&, u8);
void AppendPathNodeOffset(RouteQueue*, const RouteStep&);
RouteNode BuildRouteSearchEntry(RouteSearch*, const RouteStep&);
RouteNode PopPathEntry(RouteQueue*);
#endif
f32 SumRoutePathCosts(RouteQueue*, u32);
RouteNode* GetMutablePathEntry(RouteQueue*, u32);
u32 FindPathEntryIndex(RouteQueue*, const RouteNode&, u8);
void AppendPathRecord(RouteQueue*, const RouteNode&);
bool PrepareNextRouteBranch(RouteSearch*);

Vec GetRoutePointPosition(const RoutePoint* point) {
    return point->Position();
}

u32 FindRoutePointOffset(const Routes* self, u32 key) {
#ifdef AWL_HOST
    for (u32 i = 0; i < self->resource->count; ++i) {
        const IdPair* pair = self->PairAt(i * sizeof(IdPair));
        if (static_cast<u32>(pair->key) == key) return pair->value;
    }
    return self->resource->nodeCount * sizeof(PathNode);
#else
    u32 count = self->KeyCount();
    for (u32 i = 0; i < count; ++i) {
        const RouteKey& record = self->Key(i * sizeof(RouteKey));
        if (record.key == key) {
            return record.offset;
        }
    }
    return self->PointCount() * sizeof(RoutePoint);
#endif
}

#ifndef AWL_HOST
extern RouteAction lbl_802CAF84[];
#endif
void ResetRouteSearch(RouteSearch*);

s32 StepRouteSearch(RouteSearch* self) {
    if (self->result) {
        ResetRouteSearch(self);
    } else {
#ifdef AWL_HOST
        states8018FC28Table[self->phase](self);
#else
        (self->*lbl_802CAF84[self->phase])();
#endif
    }
    return self->result;
}

u32* GetPathNodeOffset(void*, u32);

u32 CopyRoutePositions(RouteSearch* self, Vec* output, u32 capacity) {
    u32 size = self->path.count;
    u32 count = size;
    if (size > capacity) {
        count = capacity;
    }
    for (u32 i = 0; i < count; ++i) {
#ifdef AWL_HOST
        Vec v = self->map->NodeAt(self->path.At(i))->Position();
#else
        Vec v = self->routes->Point(*GetPathNodeOffset(&self->path, i)).Position();
#endif
        output[i].x = v.x;
        output[i].y = v.y;
        output[i].z = v.z;
    }
    return count;
}

extern const RouteStep lbl_8034CF80;

void InitializeRouteSearch(RouteSearch* self) {
#ifdef AWL_HOST
    if (self->ContainsNode(self->start) && self->ContainsNode(self->goal)) {
#else
    if (self->routes->PointCount() > self->start / sizeof(RoutePoint) &&
        self->routes->PointCount() > self->goal / sizeof(RoutePoint)) {
#endif
        RouteStep step = lbl_8034CF80;
        step.point = self->start;
        RouteQueue* queue = self->Queue(0);
        AppendPathRecord(queue, BuildRouteSearchEntry(self, step));
        self->phase = 1;
    } else {
        self->phase = 4;
    }
}

void ExploreInitialRoute(RouteSearch* self) {
    RouteQueue* queue = self->Queue(0);
    if (!queue->count) {
        self->phase = 4;
        return;
    }
    RouteNode* node = GetMutablePathEntry(queue, queue->count - 1);
    if (node->point == self->goal) {
        self->Rotate(2);
        bool complete = PrepareNextRouteBranch(self);
        s32 phase = 2;
        if (complete)
            phase = 3;
        self->phase = phase;
        return;
    }
#ifdef AWL_HOST
    const RoutePoint& point = *self->map->NodeAt(node->point);
#else
    const RoutePoint& point = self->routes->Point(node->point);
#endif
    for (u32 i = 0; i < point.count; ++i) {
        RouteLink& link = node->links[i];
        if (link.State() == 3) {
            continue;
        }
#ifdef AWL_HOST
        const RouteStep& step = self->Link(point.links, link.Index());
#else
        const RouteStep& step = self->routes->Link(point.links, link.Index());
#endif
        u32 visitedCount = self->visited.count;
        if (visitedCount < FindPathNodeOffsetIndex(&self->visited, step, 1)) {
            if (link.State() == 1) {
                RouteNode next;
                next.point = step.point;
                u32 count = queue->count;
                u32 index = FindPathEntryIndex(queue, next, 1);
                link.Select();
                if (count < index) {
                    AppendPathRecord(queue, BuildRouteSearchEntry(self, step));
                    return;
                }
            }
        } else {
            link.Skip();
        }
    }
    AppendPathNodeOffset(&self->visited, *node);
    PopPathEntry(queue);
}

bool PrepareNextRouteBranch(RouteSearch* self) {
    RouteQueue* queue = self->Queue(0);
    RouteQueue* next = self->Queue(1);
    RouteQueue* previous = self->Queue(2);
    ClearPathEntries(queue);
    for (u32 i = 0; i < next->count; ++i) {
        RouteNode* node = GetMutablePathEntry(next, i);
        AppendPathRecord(queue, *node);
        for (u32 j = 0; j < 8; ++j) {
            RouteLink& link = node->links[j];
            int state = link.State();
            if (!state)
                break;
            if (state == 1) {
                link.Select();
                goto selected;
            }
        }
    }
selected:
    self->last = queue->count;
    bool complete = queue->count == next->count;
    if (previous->count && complete && SumRoutePathCosts(previous, 0) < SumRoutePathCosts(queue, 0)) {
        ClearPathEntries(queue);
        ClearPathEntries(next);
        self->Rotate(1);
        return PrepareNextRouteBranch(self);
    }
    ClearPathNodeOffsetBlocks(&self->visited);
    return complete;
}

void ExploreAlternateRoutes(RouteSearch* self) {
    RouteQueue* queue = self->Queue(0);
    RouteQueue* nextQueue = self->Queue(1);
    RouteQueue* previous = self->Queue(2);
    RouteQueue* best = previous->Size() ? previous : nextQueue;
    bool longer = SumRoutePathCosts(best, 0) < SumRoutePathCosts(queue, 0);
    RouteNode* node = GetMutablePathEntry(queue, queue->Size() - 1);
    if (node->point != self->goal) {
#ifdef AWL_HOST
        const RoutePoint& point = *self->map->NodeAt(node->point);
#else
        const RoutePoint& point = self->routes->Point(node->point);
#endif
        if (!longer) {
            for (u32 i = 0; i < point.count; ++i) {
                RouteLink& link = node->links[i];
                if (link.State() == 3) {
                    continue;
                }
#ifdef AWL_HOST
                const RouteStep& step = self->Link(point.links, link.Index());
#else
                const RouteStep& step = self->routes->Link(point.links, link.Index());
#endif
                u32 visitedCount = self->visited.count;
                if (visitedCount < FindPathNodeOffsetIndex(&self->visited, step, 1)) {
                    if (link.State() == 1) {
                        RouteNode next;
                        next.point = step.point;
                        u32 count = queue->Size();
                        u32 index = FindPathEntryIndex(queue, next, 1);
                        link.Select();
                        if (count < index) {
                            u32 size = nextQueue->Size();
                            u32 start = FindPathEntryIndex(nextQueue, next, 1);
                            if (size < start) {
                                AppendPathRecord(queue, BuildRouteSearchEntry(self, step));
                            } else {
                                for (u32 k = start; k < size; ++k) {
                                    AppendPathRecord(queue, *GetPathEntry(nextQueue, k));
                                }
                            }
                            return;
                        }
                    }
                } else {
                    link.Skip();
                }
            }
        }
        u32 active = 0;
        u32 count = point.count;
        for (u32 i = 0; i < count; ++i) {
            int state = node->links[i].State();
            if (state == 1 || state == 2) {
                ++active;
            }
        }
        if (active < 2 && node->point != self->start) {
            u32 size = previous->Size();
            if (size < FindPathEntryIndex(previous, *node, 0)) {
                size = nextQueue->Size();
                if (size < FindPathEntryIndex(nextQueue, *node, 0)) {
                    size = self->visited.count;
                    if (size < FindPathNodeOffsetIndex(&self->visited, *node, 0)) {
                        AppendPathNodeOffset(&self->visited, *node);
                    }
                }
            }
        }
        PopPathEntry(queue);
        if (queue->Size() <= self->last && PrepareNextRouteBranch(self)) {
            self->phase = 3;
        }
    } else {
        if (!longer && (!previous->Size() || SumRoutePathCosts(previous, 0) < SumRoutePathCosts(queue, 0))) {
            ClearPathEntries(previous);
            for (u32 i = 0; i < queue->Size(); ++i) {
                AppendPathRecord(previous, *GetMutablePathEntry(queue, i));
            }
        }
        if (PrepareNextRouteBranch(self)) {
            self->phase = 3;
        }
    }
}
}
