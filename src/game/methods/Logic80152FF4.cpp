#include "game/Geometry.h"
#include "game/WildPlant.h"

struct OcclusionManager;

extern "C" {
extern OcclusionManager* gOcclusionManager;
bool AreBoundsVisible(OcclusionManager*, const Bounds*);
}

enum { WildPlantDrawPriority = 0x2003 };

static inline bool BoundsVisible(const Vec& minimum, const Vec& maximum) {
    Bounds bounds(minimum.x, minimum.y, minimum.z, maximum.x, maximum.y, maximum.z);
    return AreBoundsVisible(gOcclusionManager, &bounds);
}

static inline bool InView(const WildPlant& plant) {
    Vec minimum;
    Vec maximum;
    Vec maxOffset = {1.0f, 1.0f, 1.0f};
    Vec minOffset = {-1.0f, 0.0f, -1.0f};
    const Vec& center = plant.position;
    PSVECAdd(&center, &minOffset, &minimum);
    PSVECAdd(&center, &maxOffset, &maximum);
    return BoundsVisible(minimum, maximum);
}

s32 WildPlant::LateUpdate(u32) {
    if (InView(*this)) {
        gTasks->DrawQueue::Register(this, WildPlantDrawPriority);
    }
    return 0;
}
