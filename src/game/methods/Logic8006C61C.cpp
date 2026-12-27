#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/MapWorld.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"
#include "game/Room.h"
#include "game/RoomActors.h"

extern "C" {
struct ActiveRoom {
    u8 data[0x68];
    s32 room;
};

extern ActiveRoom* gSceneController;
void PlayResidentStateMotion(Resident*, s32, s32);
extern const u8 residentClimbMotions[3];
extern Vec lbl_8024F338;
void SetResidentHeading(Resident*, const Vec*);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void SetResidentRoomAndPosition(Resident*, s32, const Vec*, s32);
void BindRouteMapData(void*, const IdResource*);
void SetRouteMap(void*, s32);
s32 MapForChangePoint(u32);
u32 FindRoutePointOffset(const void*, u32);
Vec GetRoutePointPosition(const PathNode*);
}

struct Class_802A9AC4 {
    s32 type;

    virtual ~Class_802A9AC4() {}

    Resident* resident;

    Class_802A9AC4(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

struct Class_802C11A8 {
    Class_802C11A8();
    virtual ~Class_802C11A8();
    u8 data[0x6C];
    void Reset();
};

struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

struct ActionArgs {
    s32 type;
    RoomAction room;
    s32 unused;
};

struct Class_802A8EB4 {
    virtual ~Class_802A8EB4() {}

    const IdResource* resource;

    Class_802A8EB4() : resource(NULL) {
        BindRouteMapData(this, NULL);
    }

    const PathNode* NodeAt(u32 offset) const;
};

struct Class_802A8EA8 : Class_802A8EB4 {
    virtual ~Class_802A8EA8() {}

    s32 map;

    explicit Class_802A8EA8(s32 id) : map(0) {
        SetRouteMap(this, id);
    }

    s32 KeyForValue(s32 value) const;
};

static inline void CopyStart(Vec* dest, Vec source) {
    CopyVector(dest, &source);
}

static inline void StartClimb(Resident* actor) {
    s32 index = actor->id != 22 ? (actor->id != 23 ? 2 : 1) : 0;
    PlayResidentIndexedMotion(actor, residentClimbMotions[index], 0);
}

struct Class_802A95D0 : Class_802A9AC4 {
    virtual ~Class_802A95D0();
    RoomAction action;
    s32 state;
    GameTime time;
    Class_802C11A8 search;
    Vec points[3];
    Class_802A95D0(Resident* actor, const ActionArgs& args);
};

Class_802A95D0::Class_802A95D0(Resident* actor, const ActionArgs& args)
    : Class_802A9AC4(5, actor), action(args.room), state(0), time(*gClock) {
    search.Reset();
    MapChangePoint point(action.target);
    {
        s32 id = action.target;
        s32 mapId = MapForChangePoint(id);
        Class_802A8EA8 map(mapId);
        const s32& key = map.KeyForValue(point.record->link);
        const u32& offset = FindRoutePointOffset(&map, key);
        const PathNode* const& node = map.NodeAt(offset);
        Vec position = GetRoutePointPosition(node);
        Vec direction = point.record->direction;
        CopyVector(&points[1], &position);
        CopyVector(&points[2], &points[1]);
        PSVECScale(&direction, &direction, id == 91 ? -1.0f : -2.0f);
        PSVECAdd(&position, &direction, &points[0]);
        points[0].y = points[1].y = points[2].y = 0.0f;
        switch (action.target) {
        case 13:
            CopyStart(&points[1], lbl_8024F338);
            CopyVector(&points[0], &points[1]);
            points[0].y = -2.0f;
            points[1].y = 0.0f;
            SetResidentHeading(resident, &unitZ);
            Field<PriorityMask>(resident, 0x15C)[3].Set();
            SetResidentRoomAndPosition(resident, point.Room(), &points[0], 1);
            StartClimb(resident);
            break;
        case 81:
            CopyVector(&points[0], &points[1]);
            points[1].y = 0.0f;
            points[1].y = gMapWorld->GroundHeight(&points[1]);
            points[0].y = 2.3f + points[1].y;
            Field<PriorityMask>(resident, 0x15C)[3].Set();
            SetResidentRoomAndPosition(resident, point.Room(), &points[0], 1);
            SetResidentHeading(resident, &point.record->direction);
            StartClimb(resident);
            break;
        default:
            SetResidentRoomAndPosition(resident, point.Room(), &points[0], 1);
            SetResidentHeading(resident, &point.record->direction);
            PlayResidentStateMotion(resident, 0, 0);
            break;
        }
    }
    if (Field<s32>(resident, 0x64) == gSceneController->room) {
        MapChangePoint other(point.record->link);
        state = 0;
    } else {
        state = 4;
    }
    Field<PriorityMask>(resident, 0x15C)[2].Set();
}
