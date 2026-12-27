#include "game/FrameEvents.h"

struct WildPlantManager;

extern "C" {
extern GameClock* gClockAlias;
u32 GetGameTimeDay(const GameTime*);
u32 GetGameTimeSeason(const GameTime*);
void PopulateWildPlants(WildPlantManager*, s32);

s32 RefreshSeasonalWildPlants(WildPlantManager* self, u32 events) {
    // Repopulate at midnight on the first day of a season.
    if (events & 0x10) {
        const GameClock* clock = gClockAlias;
        if (GetGameTimeDay(clock) == 0) {
            PopulateWildPlants(self, GetGameTimeSeason(clock));
        }
    }
    return 0;
}
}
