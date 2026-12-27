#include "game/RoomGroup.h"
#include "game/Camera.h"
#include "game/Directions.h"
#include "game/OrbitCamera.h"
#include "game/Task.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame ResidentLocations;
#else
struct ResidentLocations {
    u8 field00[0x2A290];
    s32 rooms[65];

    s32 Room(s32 actor) const {
        return rooms[actor];
    }
};

extern "C" ResidentLocations* gSaveGame;
#endif

static inline s32 ExpandRooms(s32 room, s32* output) {
    s32 id;
    switch (room) {
    case 83:
        id = 16;
        break;
    case 84:
        id = 14;
        break;
    default:
        *output = room;
        return 1;
    }
    RoomGroup group(id);
    u32 i;
    for (i = 0; i < group.RoomCount(); ++i, ++output) {
        *output = group.Room(i);
    }
    return i;
}

extern "C" bool CheckRequiredEventActors(u32 roomA, u32 roomB, u32 actorA, u32 actorB, u32 actorC) {
    s32 rooms[14];
    s32 actors[3];
    s32 roomCount = 0;
    if (roomA != 127 && roomA != 0) {
        roomCount = ExpandRooms(roomA, rooms);
    }
    if (roomB != 127 && roomB != 0) {
        roomCount += ExpandRooms(roomB, &rooms[roomCount]);
    }

    s32 i, j;
    s32 actorCount = 0;
    if (actorA != 63 && actorA != -1) {
        actors[actorCount++] = actorA;
    }
    if (actorB != 63 && actorB != -1) {
        actors[actorCount++] = actorB;
    }
    if (actorC != 63 && actorC != -1) {
        actors[actorCount++] = actorC;
    }

    if (actorCount && roomCount) {
        for (i = 0; i < actorCount; ++i) {
#ifdef AWL_HOST
            s32 room = gSaveGame->rooms[actors[i]];
#else
            s32 room = gSaveGame->Room(actors[i]);
#endif
            for (j = 0; j < roomCount; ++j) {
                if (room == rooms[j]) {
                    break;
                }
            }
            if (j >= roomCount) {
                return false;
            }
        }
    }
    return true;
}

static inline ResidentLocations* SavedLocations() { return gSaveGame; }

extern "C" bool CheckEventRoomExclusions(u32 roomA, u32 roomB, u32 actorA, u32 actorB, u32 actorC, u32 exclusive) {
    s32 rooms[14];
    s32 actors[3];
    s32 roomCount = 0;
    if (roomA != 127 && roomA != 0) {
        roomCount = ExpandRooms(roomA, rooms);
    }
    if (roomB != 127 && roomB != 0) {
        roomCount += ExpandRooms(roomB, &rooms[roomCount]);
    }

    s32 i, j;
    int room;
    s32 actorCount = 0;
    if (actorA != 63 && actorA != -1) {
        actors[actorCount++] = actorA;
    }
    if (actorB != 63 && actorB != -1) {
        actors[actorCount++] = actorB;
    }
    if (actorC != 63 && actorC != -1) {
        actors[actorCount++] = actorC;
    }

    if (actorCount && roomCount) {
        ResidentLocations* save = SavedLocations();
        if (!exclusive) {
            for (i = 0; i < actorCount; ++i) {
#ifdef AWL_HOST
                room = save->rooms[actors[i]];
#else
                room = save->Room(actors[i]);
#endif
                for (j = 0; j < roomCount; ++j) {
                    if (room == rooms[j]) {
                        return false;
                    }
                }
            }
        } else {
            for (s32 actor = 1; actor < 39; ++actor) {
#ifdef AWL_HOST
                room = save->rooms[actor];
#else
                room = save->Room(actor);
#endif
                for (j = 0; j < roomCount; ++j) {
                    if (room == rooms[j]) {
                        for (i = 0; i < actorCount; ++i) {
                            if (actor == actors[i]) {
                                break;
                            }
                        }
                        if (i >= actorCount) {
                            return false;
                        }
                    }
                }
            }
        }
    }
    return true;
}

struct CameraTask : Task, OrbitCamera {
    Vec up;
    Mtx view;
    u32 drawPriority;

    CameraTask();
    virtual ~CameraTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
};

CameraTask::CameraTask() : up(axisUp), drawPriority(3) {}

CameraTask::~CameraTask() {}

struct RuntimeState;

extern "C" {
void SetShadowGroundPoint(void*, const Vec&);
void SetRuntimeCameraPose(RuntimeState*, const Vec*, const Vec*);
extern void* gShadowManager;
extern RuntimeState* gRuntimeState;
}

static inline void ClampEye(Vec& eye, const Vec& min, const Vec& max) {
    if (eye.x < min.x) {
        eye.x = min.x;
    }
    if (eye.x > max.x) {
        eye.x = max.x;
    }
    if (eye.y < min.y) {
        eye.y = min.y;
    }
    if (eye.y > max.y) {
        eye.y = max.y;
    }
    if (eye.z < min.z) {
        eye.z = min.z;
    }
    if (eye.z > max.z) {
        eye.z = max.z;
    }
}

extern "C" void ApplyOrbitCameraState(CameraTask* self, const OrbitView* camera) {
    Mtx yaw, pitch;
    Vec center, delta;
    center.x = 0.0f;
    center.y = 0.0f;
    center.z = camera->settings.distance;
    PSMTXRotRad(pitch, 'x', camera->settings.rotation.x + camera->orbitRotation.x);
    PSMTXRotRad(yaw, 'y', camera->settings.rotation.y + camera->orbitRotation.y);
    PSMTXConcat(yaw, pitch, yaw);
    PSMTXMultVec(yaw, &center, &delta);
    PSVECAdd(&camera->settings.position, &camera->settings.target, &center);
    PSVECAdd(&center, &delta, &self->eye);
    self->target = &self->center;
    CopyVector(&self->center, &center);
    CopyVector(&self->up, &axisUp);
    if (camera->limited) {
        Vec min, max;
        CopyVector(&min, &camera->minimum);
        CopyVector(&max, &camera->maximum);
        ClampEye(self->eye, min, max);
        PSVECSubtract(&self->eye, &delta, &self->center);
    }
    RecomputeCameraOrbit(*self);
}

s32 CameraTask::LateUpdate(u32 events) {
    if (target != &center) {
        PSVECAdd(target, &offset, &center);
    }
    UpdateOrbitCamera(*this);
    Mtx rotation;
    Vec rotatedUp;
    BuildOrbitCameraRotation(*this, rotation);
    PSMTXMultVec(rotation, &up, &rotatedUp);
    C_MTXLookAt(view, &eye, &rotatedUp, &center);
    gCamera->SetView(view);
    SetShadowGroundPoint(gShadowManager, center);
    SetRuntimeCameraPose(gRuntimeState, &eye, &center);
    return 0;
}
