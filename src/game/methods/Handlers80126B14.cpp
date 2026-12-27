#include "dolphin/gx/GXTev.h"
#include "game/MapContacts.h"
#include "game/ResourceArchive.h"
#include "game/VectorMath.h"

struct ShadowShader {
    virtual ~ShadowShader();
    virtual void Begin();
    virtual void End();
};

struct WaypointPath;

struct PathCursor {
    virtual ~PathCursor();
    virtual void Start(Vec* position) = 0;
    virtual Vec Step(Vec* position) = 0;
    virtual bool Finished(Vec* position) = 0;
    virtual bool Snap() = 0;

    WaypointPath* path;
    u32 index;
    Vec heading;
};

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
    s32 otherRoom;
    Vec otherPosition;
};
#endif

extern "C" {
bool HasWaypointData(const WaypointPath*);
bool IsPathCursorAtLastWaypoint(const PathCursor*);
extern bool shadowManagerInitialized;
extern ShadowShader* shadowReceiverShader;

bool OpenEventResourceDirectory(ResourceDirectory* directory, void* data) {
    return directory->Open(data);
}

void EndShadowShader() {
    if (!shadowManagerInitialized) {
        GXSetAlphaCompare(GX_GREATER, 0x7F, GX_AOP_OR, GX_GREATER, 0x7F);
        return;
    }
    shadowReceiverShader->End();
}

bool IsWaypointPathFinished(WaypointPath* path) {
    return path->cursor->Finished(&path->position);
}

bool SnapToWaypointPath(WaypointPath* path) {
    path->cursor->Snap();
    return true;
}

void StartWaypointPath(WaypointPath* path, const Vec* position) {
    CopyVector(&path->position, position);
    path->position.y = 0.0f;
    path->cursor->Start(&path->position);
}

bool TryGetPathContactTarget(const WaypointPath* path, ContactTarget* target) {
    if (IsPathCursorAtLastWaypoint(path->cursor)) {
        CopyVector(&target->position, &path->points[path->cursor->index]);
#ifdef AWL_HOST
        target->otherRoom = path->room;
        CopyVector(&target->otherPosition, &path->roomPosition);
#else
        target->otherRoom = path->otherRoom;
        CopyVector(&target->otherPosition, &path->otherPosition);
#endif
        return true;
    }
    return false;
}

static inline bool AtPathEnd(const PathCursor* cursor, const Vec* position) {
    if (!HasWaypointData(cursor->path)) {
        return true;
    }
    const WaypointPath* path = cursor->path;
    const Vec& last = path->points[path->count - 1];
    return last.x == position->x && last.z == position->z;
}

bool IsStraightCursorFinished(const PathCursor* cursor, const Vec* position) {
    return AtPathEnd(cursor, position);
}

bool IsCurvedCursorFinished(const PathCursor* cursor, const Vec* position) {
    return AtPathEnd(cursor, position);
}
}

#include "game/Task.h"

extern "C" void ResetEventCameraTask(Task* camera) {
    static_cast<ScheduledTask&>(*camera).Unlink();
    static_cast<DrawTask&>(*camera).Unlink();
}
