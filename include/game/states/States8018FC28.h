#ifndef GAME_STATES_STATES8018FC28_H
#define GAME_STATES_STATES8018FC28_H

#include "game/PathBlocks.h"

struct PathMap;

struct States8018FC28 {
    States8018FC28(PathMap* map);
    virtual ~States8018FC28() {}

    PathMap* map;
    void* evaluator;
    u32 start;
    u32 goal;
    s32 result;
    s32 phase;
    u32 current;
    u32 last;
    PathBlocks<u32> path;
    PathBlocks<PathRecord> queues[3];
    PathBlocks<u32> visited;

    s32 InitializeRouteSearch();
    s32 ExploreInitialRoute();
    s32 ExploreAlternateRoutes();
    s32 CompleteRouteSearch();
    s32 FailRouteSearch();
};

#endif
