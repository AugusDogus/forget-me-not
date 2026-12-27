#include "game/FrameEvents.h"
#include "game/Random.h"

extern "C" {
void DrawPagedItemMenu(void*);
void ResetWaypointPath(void*);
extern u8 lbl_802C11A8[];
extern u8 lbl_802C143C[];
extern u8 lbl_802FBBFC[];
extern s32** lbl_80349214;
extern s32 environmentSkyTask;
extern s32 environmentSunTask;
extern s32 environmentMoonTask;
extern s32 environmentCloudTask;
extern s32 environmentDropTask;
extern s32 environmentLeafTask;
extern s32 environmentStarTask;
extern s32 environmentWindTask;
extern s32 environmentTerrainTask;
extern s32 environmentLightsTask;
extern s32 environmentMapObjectTask;
extern s32 environmentFarmPlotsTask;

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
