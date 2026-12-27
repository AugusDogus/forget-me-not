#include "game/states/States8018FC28.h"

typedef States8018FC28 Owner;

s32 (States8018FC28::*states8018FC28Table[])() = {
    &Owner::InitializeRouteSearch,
    &Owner::ExploreInitialRoute,
    &Owner::ExploreAlternateRoutes,
    &Owner::CompleteRouteSearch,
    &Owner::FailRouteSearch,
};

States8018FC28::States8018FC28(PathMap* map)
    : map(map), evaluator(NULL), start(0), goal(0), result(0), phase(0), current(0), last(0) {}
