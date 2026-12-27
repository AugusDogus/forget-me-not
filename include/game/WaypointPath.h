#ifndef GAME_WAYPOINT_PATH_H
#define GAME_WAYPOINT_PATH_H

#include "dolphin/mtx.h"

struct PathCursor;
struct ContactTarget;

struct WaypointPath {
    virtual ~WaypointPath();
    const Vec* points;
    u32 count;
    f32 speed;
    Vec position;
    PathCursor* cursor;
    u8 storage[0x40];
    s32 room;
    Vec roomPosition;
};

extern "C" {
void ResetWaypointPath(WaypointPath*);
WaypointPath* SetWaypointPathData(WaypointPath*, const Vec*, u32, f32);
WaypointPath* SetWaypointPathRoom(WaypointPath*, s32, const Vec*);
void SetWaypointPathMode(WaypointPath*, s32);
void StartWaypointPath(WaypointPath*, const Vec*);
void AdvanceWaypointPath(WaypointPath*, u32);
bool HasWaypointData(const WaypointPath*);
bool IsWaypointPathFinished(WaypointPath*);
bool TryGetPathContactTarget(const WaypointPath*, ContactTarget*);
bool SnapToWaypointPath(WaypointPath*);
const Vec* GetWaypointPathHeading(WaypointPath*);
}

#endif
