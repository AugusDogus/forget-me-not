#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/Location.h"
#include "game/MapContacts.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/ResidentRoute.h"

extern "C" {
void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);

void PlaceResidentAtLocation(Resident* self, s32 location) {
    const u32 map = MapForLocation(location);
    const s32 room = RoomForMap(map);
    IdMapController selection = {};
    SetRouteMap(&selection, map);
    if (!selection.resource) return;
    ReleaseResidentMapKey(self);
    const u32 key = selection.Select(location, &AwlResidentMapHistory());
    const u32 offset = FindRoutePointOffset(&selection, key);
    if (offset % sizeof(PathNode) || offset / sizeof(PathNode) >= selection.resource->nodeCount) return;
    const Vec point = selection.NodeAt(offset)->Position();
    ReserveResidentMapKey(self, map, key);
    SetResidentRoomAndPosition(self, room, point, true);
}
}
#else
extern "C" {
extern void* gSceneController;
extern const ContactTarget lbl_8024EF20;

static inline void AdjustHeight(Resident* self, Vec& position) {
    bool fixedHeight = Field<PriorityMask>(self, 0x15C)[3].value != 0;
    if (!fixedHeight) {
        s32 currentRoom = Field<s32>(gSceneController, 0x68);
        if (currentRoom == self->room) {
            position.y = gMapWorld->GroundHeight(&position);
        }
    }
}

static inline void SetPosition(Resident* self, s32 room, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
    SetActorLocation(&Field<ItemGroup59>(self, 0x30), room, &position);
    gSaveGame->SetPosition(self->id, room, position);
    if (check) {
        ActorRoomChange::CheckContact(Field<MapContact>(self, 0xF8), self->id, room, position,
                                      lbl_8024EF20);
    }
}
}

struct MapResource {
    MapResource();

    virtual ~MapResource() {}

    const IdResource* resource;
};

struct MapSelection : MapResource {
    MapSelection(u32 index);

    virtual ~MapSelection() {}

    s32 map;
    s32 Select(s32 location, const IdHistory*) const;
    const PathNode* NodeAt(u32) const;
};

extern "C" {
void BindRouteMapData(MapResource*, const IdResource*);
void SetRouteMap(MapSelection*, s32);
s32 SelectResidentMapKey(const MapSelection*, s32, const IdHistory*);
const IdHistory* GetResidentMapHistory(const Resident*);
u32 FindRoutePointOffset(const MapSelection*, u32);
Vec GetRoutePointPosition(const PathNode*);
void ReserveResidentMapKey(Resident*, u32, u32);
}

inline MapSelection::MapSelection(u32 index) : map(0) {
    SetRouteMap(this, index);
}

inline MapResource::MapResource() : resource(NULL) {
    BindRouteMapData(this, NULL);
}

inline s32 MapSelection::Select(s32 location, const IdHistory* history) const {
    return SelectResidentMapKey(this, location, history);
}

extern "C" void PlaceResidentAtLocation(Resident* self, s32 location) {
    u32 map = MapForLocation(location);
    s32 room = RoomForMap(map);
    MapSelection selection(map);
    ReleaseResidentMapKey(self);
    u32 key = selection.Select(location, GetResidentMapHistory(self));
    Vec point = GetRoutePointPosition(selection.NodeAt(FindRoutePointOffset(&selection, key)));
    ReserveResidentMapKey(self, map, key);
    SetPosition(self, room, point, true);
}
#endif
