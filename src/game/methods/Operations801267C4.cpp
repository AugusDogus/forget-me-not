#include "game/FrameEvents.h"
#include "game/Random.h"

extern "C" {
void DrawPagedItemMenu(void*);
void ResetWaypointPath(void*);
extern u8 lbl_802C11A8[];
extern u8 lbl_802C143C[];
extern u8 lbl_802FBBFC[];
extern s32** lbl_80349214;
extern saddr environmentSkyTask;
extern saddr environmentSunTask;
extern saddr environmentMoonTask;
extern saddr environmentCloudTask;
extern saddr environmentDropTask;
extern saddr environmentLeafTask;
extern saddr environmentStarTask;
extern saddr environmentWindTask;
extern saddr environmentTerrainTask;
extern saddr environmentLightsTask;
extern saddr environmentMapObjectTask;
extern saddr environmentFarmPlotsTask;

s32 DrawDialogueItemMenu() {
    DrawPagedItemMenu(lbl_802FBBFC);
    return 0;
}

u32 RollDialogueThreshold(const u32& low, const u32& high) {
    u32 first = low;
    return first + NextRandom() % (high - first + 1);
}

bool MatchesEventYearRange(u32 firstYear, u32 duration) {
    u32 year = gClock->YearInChapter();
    u8 allowed = 0;
    if (firstYear <= year && year <= firstYear + duration) {
        allowed = 1;
    }
    return allowed;
}

s32** ConstructWaypointPath(s32** arg0) {
    *arg0 = (s32*)lbl_802C11A8;
    ResetWaypointPath(arg0);
    return arg0;
}

s32** ConstructEnvironment(s32** arg0) {
    lbl_80349214 = arg0;
    *arg0 = (s32*)lbl_802C143C;
    environmentSkyTask = 0;
    environmentSunTask = 0;
    environmentMoonTask = 0;
    environmentCloudTask = 0;
    environmentDropTask = 0;
    environmentLeafTask = 0;
    environmentStarTask = 0;
    environmentWindTask = 0;
    environmentTerrainTask = 0;
    environmentLightsTask = 0;
    environmentMapObjectTask = 0;
    environmentFarmPlotsTask = 0;
    return arg0;
}
}
