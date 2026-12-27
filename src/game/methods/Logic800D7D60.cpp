#include "game/Memory.h"
#include "game/SkyTasks.h"

extern "C" {
BeginSkyOverlay* beginOverlay;
EndSkyOverlay* endOverlay;
SunRays* sunRays;
SunFlare* sunFlare;
SunGlare* sunGlare;
MoonGlow* moonGlow;
}

SunTask::SunTask() : visibility(30) {
    beginOverlay = new ("ObjectSun.cpp", 197) BeginSkyOverlay;
    endOverlay = new ("ObjectSun.cpp", 198) EndSkyOverlay;
    sunRays = new ("ObjectSun.cpp", 200) SunRays;
    sunFlare = new ("ObjectSun.cpp", 201) SunFlare;
    sunGlare = new ("ObjectSun.cpp", 202) SunGlare;
    moonGlow = new ("ObjectSun.cpp", 203) MoonGlow;
}

MoonGlow::~MoonGlow() {}

SunGlare::~SunGlare() {}

SunFlare::~SunFlare() {}

SunRays::~SunRays() {}

EndSkyOverlay::~EndSkyOverlay() {}

BeginSkyOverlay::~BeginSkyOverlay() {}

extern "C" void GXPeekZ(u16, u16, u32*);

void SkyDepth::Read() {
    GXPeekZ(x, y, &depth);
}
