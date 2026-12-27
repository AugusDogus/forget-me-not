#include "game/Wind.h"

struct WindSway;

struct MotionRoute {
    s32 count;
    const Vec* points;
};

struct MotionRouteSelection {
    virtual ~MotionRouteSelection();
    const MotionRoute* record;
};

extern "C" {
void ApplyWindSway(WindSway*, const Mtx, Mtx);
extern const MotionRoute lbl_802965D0[];
extern WindSway plantWindSway;
extern WindSway grassWindSway;

MotionRouteSelection* SelectMotionRoute(MotionRouteSelection* route, s32 index) {
    route->record = &lbl_802965D0[index];
    return route;
}

void ApplyPlantWindTransform(Wind::Manager*, const Mtx input, Mtx output) {
    ApplyWindSway(&plantWindSway, input, output);
}

void ApplyGrassWindTransform(Wind::Manager*, const Mtx input, Mtx output) {
    ApplyWindSway(&grassWindSway, input, output);
}
}
