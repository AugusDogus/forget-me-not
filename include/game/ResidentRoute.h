#ifndef GAME_RESIDENT_ROUTE_H
#define GAME_RESIDENT_ROUTE_H

#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/RouteSearch.h"
#include "game/WaypointPath.h"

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

struct ActionArgs;

// Keep the recovered class name for the action factory and its virtual method bindings.
struct Class_802A9690 : ResidentAction {
    Class_802A9690(Resident*, const ActionArgs&);
    virtual ~Class_802A9690();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Update();
    void Query(void* result);

    RoomAction action;
    s32 state;
    s32 key;
    Vec target;
    s32 index;
    s32 next;
    IdMapController map;
    RouteStart search;
    RouteSearch path;
};

typedef Class_802A9690 ResidentRoute;
typedef char ResidentRouteFitsActionSlot[
    sizeof(ResidentRoute) <= sizeof(((Resident*)0)->mainStorage) ? 1 : -1];

struct Class_802A964C : ResidentAction {
    Class_802A964C(Resident*, const RoomAction&);
    virtual ~Class_802A964C();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Update();
    s32 Event(void* event);
    bool Busy();
    void Query(void* result);

    RoomAction action;
    f32 speed;
    s32 state;
    WaypointPath path;
    MapContact* contact;
};

typedef Class_802A964C ResidentWalk;
typedef char ResidentWalkFitsActionSlot[
    sizeof(ResidentWalk) <= sizeof(((Resident*)0)->mainStorage) ? 1 : -1];

void RestartResidentRoute(Resident*, const RoomAction&);

extern "C" {
void SetRouteMap(IdMapController*, s32);
void ResetRouteStartSearch(RouteStart*, const IdMapController*, const Vec&);
s32 StepRouteStartSearch(RouteStart*);
u32 FindRouteKeyOffset(const IdMapController*, u32);
u32 FindRoutePointOffset(const IdMapController*, u32);
u32 ReserveResidentMapKey(Resident*, s32, u32);
IdHistory* GetResidentMapHistory(const Resident*);
RoomActionData PrepareResidentPathAction(ResidentRoute*);
}

#endif
