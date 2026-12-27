#include "game/IdMapController.h"
#include "game/PathBlocks.h"

struct RouteSearch {
    virtual ~RouteSearch();
    const IdMapController* map;
    u32 fields[7];
    PathBlocks<u32> pending;
    PathBlocks<PathRecord> choices[3];
    PathBlocks<u32> path;
};

RouteSearch::~RouteSearch() {}

extern "C" u32 GetPathNodeByteOffset(u32 index) {
    return index * sizeof(PathNode);
}
