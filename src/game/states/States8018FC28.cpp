#include "game/states/States8018FC28.h"

#ifdef AWL_HOST
#include "game/RouteSearch.h"
void (*states8018FC28Table[])(RouteSearch*) = {
    InitializeRouteSearch,
    ExploreInitialRoute,
    ExploreAlternateRoutes,
    CompleteRouteSearch,
    FailRouteSearch,
};
#else
typedef States8018FC28 Owner;

s32 (States8018FC28::*states8018FC28Table[])() = {
    &Owner::InitializeRouteSearch,
    &Owner::ExploreInitialRoute,
    &Owner::ExploreAlternateRoutes,
    &Owner::CompleteRouteSearch,
    &Owner::FailRouteSearch,
};
#endif

States8018FC28::States8018FC28(PathMap* map)
    : map(map), evaluator(NULL), start(0), goal(0), result(0), phase(0), current(0), last(0) {}
