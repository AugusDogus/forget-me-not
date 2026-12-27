#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#include "game/IdMapController.h"

#ifdef AWL_HOST
#include "game/ResidentRoute.h"
#include "game/Random.h"
#include "game/Room.h"
#else
struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction action;
    u32 words[4];
};
#endif

extern "C" {
extern const RoomActionData emptyResidentRoomAction;
extern const u8 residentScheduledRouteFlag;
extern const u8 lbl_8034A4D5;
#ifdef AWL_HOST
u32 CopyRoutePositions(RouteSearch*, Vec*, u32);
void ResetRouteSearch(RouteSearch*);
#else
extern const u32 lbl_8034A4FC;
u32 CopyRoutePositions(void*, Vec*, u32);
void ResetRouteSearch(void*);
#endif
}

static inline RoomActionData MakeRoomAction(s32 id, s32 target, s32 location, s32 first,
                                            bool second) {
    RoomActionData data = emptyResidentRoomAction;
    u32 flags = 0;
    if (first) {
        flags |= residentScheduledRouteFlag;
    }
    if (second) {
        flags |= lbl_8034A4D5;
    }
    data.action.flags = flags;
    data.action.id = id;
    data.action.target = target;
    data.action.location = location;
    return data;
}

#ifdef AWL_HOST
extern "C" RoomActionData PrepareResidentPathAction(ResidentRoute* self) {
    const RoomAction& action = self->action;
    if (action.flags & 4) {
        RoomActionData preset = {action};
        return preset;
    }
    s32 target = -1;
    bool more = false;
    if (self->index == -1) {
        Resident* actor = self->resident;
        const u32 capacity = sizeof(actor->waypoints) / sizeof(actor->waypoints[0]);
        more = self->path.path.count > capacity;
        actor->waypointCount = CopyRoutePositions(&self->path, actor->waypoints, capacity);
        if (!actor->waypointCount) {
            actor->waypoints[0] = actor->position;
            actor->waypoints[0].y = 0.0f;
            actor->waypointCount = 1;
        }
        ResetRouteSearch(&self->path);
        target = self->map.ValueForKey(self->key);
    }
    return MakeRoomAction(action.id, target, action.location, action.flags & 1, more);
}
#else
extern "C" RoomActionData PrepareResidentPathAction(u8* self) {
    if (!(Field<u8>(self, 0xC) & 4)) {
        s32 target = -1;
        bool more = false;
        if (Field<s32>(self, 0x30) == -1) {
            more = Field<u32>(self, 0x98) > lbl_8034A4FC;
            Vec* points = &Field<Vec>(Field<Resident*>(self, 8), 0x358);
            u32 count = CopyRoutePositions(self + 0x6C, points, lbl_8034A4FC);
            Resident* actor = Field<Resident*>(self, 8);
            Field<u32>(actor, 0x148) = count;
            if (Field<u32>(actor, 0x148) == 0) {
                CopyVector(points, &Field<Vec>(Field<Resident*>(self, 8), 0x4C));
                points->y = 0.0f;
                Field<u32>(Field<Resident*>(self, 8), 0x148) = 1;
            }
            ResetRouteSearch(self + 0x6C);
            target = Field<IdMapController>(self, 0x38).ValueForKey(Field<s32>(self, 0x20));
        }
        s32 id = Field<s32>(self, 0x10);
        s32 location = Field<s32>(self, 0x18);
        return MakeRoomAction(id, target, location, Field<u8>(self, 0xC) & 1, more);
    }
    return Field<RoomActionData>(self, 0xC);
}
#endif

extern "C" {
#ifdef AWL_HOST
bool SetResidentPresetRouteActive(Resident*, u32, bool);
#else
void SetResidentPresetRouteActive(Resident*, s32, s32);
#endif
void SetResidentMotionState(Resident*, s32);
void EndResidentLookAt(Resident*);
}

#ifdef AWL_HOST
void* operator new(size_t, void*);

struct MotionRoute {
    s32 count;
    const Vec* points;
};

extern const MotionRoute motionRoutes[5];
extern const s8 routeChoices[4];
extern u32 residentRouteIndexMin, residentRouteIndexMax;
extern "C" ResidentSave* GetResidentSave(Resident*);
extern "C" void InitializeResidentMovementSpeed(ResidentWalk*);

Class_802A964C::Class_802A964C(Resident* actor, const RoomAction& room)
    : ResidentAction(3, actor), action(room), speed(0.0f), state(0), contact(&actor->contact) {
    ResetWaypointPath(&path);
    GetResidentSave(resident);
    InitializeResidentMovementSpeed(this);
    if (action.flags & 4) {
        const u32 first = residentRouteIndexMin;
        const u32 index = first + NextRandom() % (residentRouteIndexMax - first + 1);
        const MotionRoute& preset = motionRoutes[routeChoices[index]];
        SetWaypointPathData(&path, preset.points, preset.count, speed);
    } else {
        SetWaypointPathData(&path, actor->waypoints, actor->waypointCount, speed);
    }
    SetWaypointPathMode(&path, 1);
    StartWaypointPath(&path, &actor->position);
    if (action.flags & 4) SetResidentPresetRouteActive(actor, actor->id != 13 ? 1 : 0, true);
    if (action.target != -1) {
        MapChangePoint point(action.target);
        SetWaypointPathRoom(&path, point.Room(), &point.record->position);
    }
}

extern "C" ResidentAction* ConstructResidentWaypoint(void* storage, Resident* actor,
                                                     const RoomAction& room) {
    return new (storage) ResidentWalk(actor, room);
}
#else
struct Class_802C11A8 {
    virtual ~Class_802C11A8();
};

struct Class_802A964C : ResidentAction {
    virtual ~Class_802A964C();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Update();
    s32 Event(void* event);
    bool Busy();
    void Query(void* result);
    u8 flags;
    u8 data0D[0x17];
    Class_802C11A8 state;
};
#endif

Class_802A964C::~Class_802A964C() {
    s32 id = resident->id;
#ifdef AWL_HOST
    if (action.flags & 4) {
#else
    if (flags & 4) {
#endif
        SetResidentPresetRouteActive(resident, id != 13 ? 1 : 0, 0);
    }
    switch (id) {
    case 1:
    case 11:
    case 14:
        SetResidentMotionState(resident, 0);
        break;
    }
    EndResidentLookAt(resident);
}
