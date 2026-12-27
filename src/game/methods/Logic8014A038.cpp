#include "game/TaskCallbacks.inl"
#include "game/Directions.h"

struct WindTask : Task {
    WindTask();
    virtual ~WindTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
};

WindTask::WindTask() {}

WindTask::~WindTask() {}

struct WindEffect {
    virtual ~WindEffect();
    WindEffect();
    u8 fields[0x48 - 4];
};

static Vec windNorth = axisNorth;
static Vec windSouth = axisSouth;
static Vec windWest = axisWest;
static Vec windEast = axisEast;
static WindEffect wind;
static WindEffect gust;

// Keep the two effect registrations ahead of the inline wind destructors.
#include "game/Wind.h"

Wind::Manager::~Manager() {}

struct ResidentFlags : BitMask<16> {
    ResidentFlags() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct ResidentFilter {
    virtual ~ResidentFilter();
    const u8* data;
};

extern "C" bool TestResidentLocationFlag(const ResidentFilter* filter, const u32* slot) {
    ResidentFlags flags;
    flags.Load(18, filter->data);
    return flags[*slot].value != 0;
}
