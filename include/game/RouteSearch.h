#ifndef GAME_ROUTE_SEARCH_H
#define GAME_ROUTE_SEARCH_H

#include "game/IdMapController.h"
#include "game/PathBlocks.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
typedef PathBlocks<PathRecord> RouteQueue;

struct PathLinkScore {
    f32 distance;
    u32 index;
};

struct PathScoreList {
    PathScoreList() : count(0) {}
    virtual ~PathScoreList() {}
    u32 count;
    PathLinkScore items[8];
};
#endif

struct RouteSearch {
#ifdef AWL_HOST
    explicit RouteSearch(const IdMapController* value)
        : map(value), evaluator(NULL), start(0), goal(0), result(0), phase(0), current(0), last(0) {}
#endif
    virtual ~RouteSearch();

    const IdMapController* map;
    Method1<0, 0xC, f32, u32>* evaluator;
    u32 start, goal;
    s32 result, phase;
    u32 current, last;
    PathBlocks<u32> path;
    PathBlocks<PathRecord> queues[3];
    PathBlocks<u32> visited;

#ifdef AWL_HOST
    RouteQueue* Queue(u32 index) { return &queues[(current + index) % 3]; }
    void Rotate(u32 amount) { current = (current + amount) % 3; }

    const RouteStep& Link(u32 offset, u32 index) const {
        const u8* data = reinterpret_cast<const u8*>(map->resource);
        const u8* links = data + map->resource->field14 + offset;
        return reinterpret_cast<const RouteStep*>(links)[index];
    }

    void ClearBranches() {
        for (u32 i = 0; i < 3; ++i) queues[i].Clear();
        visited.Clear();
    }
#endif

    bool ContainsNode(const u32& offset) const {
#ifdef AWL_HOST
        if (!map || !map->resource || offset % sizeof(PathNode)) return false;
#endif
        return map->resource->nodeCount > offset / sizeof(PathNode);
    }
};

#ifdef AWL_HOST
extern "C" {
void ClearRouteSearchQueues(RouteSearch*);
void InitializeRouteSearch(RouteSearch*);
void ExploreInitialRoute(RouteSearch*);
void ExploreAlternateRoutes(RouteSearch*);
void CompleteRouteSearch(RouteSearch*);
void FailRouteSearch(RouteSearch*);
}
PathRecord BuildRouteSearchEntry(RouteSearch*, const RouteStep&);
PathRecord PopPathEntry(RouteQueue*);
#endif

#endif
