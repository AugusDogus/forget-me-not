#include "game/ChildSkillPercent.inl"
#include "game/DayTimer.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

struct PathCursor;

#ifdef AWL_HOST
#include "game/WaypointPath.h"
#else
struct WaypointPath {
    virtual ~WaypointPath();
    Vec* points;
    u32 count;
    f32 speed;
    Vec position;
    PathCursor* cursor;
    u8 storage[0x40];
    s32 room;
    Vec roomPosition;
};
#endif

extern "C" {
ResidentRecord* FindSavedResident(void*, s32);
const Vec* GetPathCursorHeading(PathCursor*);
const Vec* GetHorizontalCameraPosition(DayTimer*, Vec*);
}

extern "C" {
u32 GetChildRanchingAbilityPercent() { return AbilityPercent(ChildStats::Ranching); }
u32 GetChildFarmingAbilityPercent() { return AbilityPercent(ChildStats::Farming); }
u32 GetChildAthleticsAbilityPercent() { return AbilityPercent(ChildStats::Athletics); }
u32 GetChildMusicAbilityPercent() { return AbilityPercent(ChildStats::Music); }
u32 GetChildArtAbilityPercent() { return AbilityPercent(ChildStats::Art); }
u32 GetChildScholarshipAbilityPercent() { return AbilityPercent(ChildStats::Scholarship); }

u32 GetChildRanchingInterestPercent() { return InterestPercent(ChildStats::Ranching); }
u32 GetChildFarmingInterestPercent() { return InterestPercent(ChildStats::Farming); }
u32 GetChildAthleticsInterestPercent() { return InterestPercent(ChildStats::Athletics); }
u32 GetChildMusicInterestPercent() { return InterestPercent(ChildStats::Music); }
u32 GetChildArtInterestPercent() { return InterestPercent(ChildStats::Art); }
u32 GetChildScholarshipInterestPercent() { return InterestPercent(ChildStats::Scholarship); }

void AdjustResidentAffinity(s32 id, s32 delta) {
    ResidentRecord* resident = FindSavedResident(gSaveGame, id);
    SetResidentMood(FindSavedResident(gSaveGame, id), resident->mood + delta);
}

bool MatchesEventCalendarMask(u32 mask, s32 index) {
    return static_cast<u8>((mask & (1u << index)) != 0);
}
}

extern "C" {
#ifdef AWL_HOST
WaypointPath* SetWaypointPathRoom(WaypointPath* path, s32 room, const Vec* position) {
#else
WaypointPath* SetWaypointPathRoom(WaypointPath* path, s32 room, Vec* position) {
#endif
    path->room = room;
    CopyVector(&path->roomPosition, position);
    return path;
}

bool HasWaypointData(const WaypointPath* path) {
    bool valid = false;
    if (path->points && path->count) {
        valid = true;
    }
    return valid;
}

const Vec* GetWaypointPathHeading(WaypointPath* path) {
    return GetPathCursorHeading(path->cursor);
}

#ifdef AWL_HOST
WaypointPath* SetWaypointPathData(WaypointPath* path, const Vec* points, u32 count, f32 speed) {
#else
WaypointPath* SetWaypointPathData(WaypointPath* path, Vec* points, u32 count, f32 speed) {
#endif
    path->points = points;
    path->count = count;
    path->speed = speed / 30.0f;
    return path;
}

bool WrapWeatherCoordinate(f32* coordinate, f32 minimum, f32 maximum) {
    f32 value = *coordinate;
    if (value < minimum) {
        *coordinate = value + (maximum - minimum);
        return true;
    }
    if (value > maximum) {
        *coordinate = value - (maximum - minimum);
        return true;
    }
    return false;
}

void GetSunAndMoonLightCenter(DayTimer* timer, Vec* center) {
    GetHorizontalCameraPosition(timer, center);
}
}
