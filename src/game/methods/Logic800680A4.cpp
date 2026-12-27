#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/Location.h"
#include "game/ResidentDirections.inl"
#include "game/IdMapController.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#include "game/ResidentRoute.h"
#include "game/Location.h"
#include "game/Directions.h"

extern "C" {
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
Vec UnpackMotionPosition(u32);
}

Class_802A97C0::Class_802A97C0(Resident* actor) : ResidentAction(11, actor), turn() {
    const Vec& position = actor->position;
    Vec target;
    PSVECScale(&actor->direction, &target, 2.0f);
    PSVECAdd(&position, &target, &target);
    const ResidentMotion::Move* move = ResidentSequence(actor).Movement();
    if (move) {
        switch (move->facing) {
        case ResidentMotion::TowardLocation:
        case ResidentMotion::AwayFromLocation: {
            if (!move->destination) break;
            IdMapController map = {};
            SetRouteMap(&map, MapForRoom(actor->room, &position));
            if (!map.resource) break;
            const u32 offset = FindRoutePointOffset(&map, map.Select(move->destination, NULL));
            if (offset < map.resource->nodeCount * sizeof(PathNode))
                target = map.NodeAt(offset)->Position();
            break;
        }
        case ResidentMotion::TowardPoint:
        case ResidentMotion::AwayFromPoint:
            target = UnpackMotionPosition(move->destination);
            break;
        }
        if (move->facing == ResidentMotion::AwayFromLocation ||
            move->facing == ResidentMotion::AwayFromPoint) {
            PSVECSubtract(&position, &target, &target);
            PSVECAdd(&position, &target, &target);
        }
    }
    BeginTurnTowardPoint(&turn, &target, &position, &actor->direction);
}
#else
struct Class_802A9810 {
    Class_802A9810(const Class_802A9810&);

    virtual ~Class_802A9810() {}

    s32 type;
    bool reverse;
    Vec point;
    s32 Location() const;
    Vec Position() const;
};

struct Class_802C4620 {
    Class_802C4620(const Class_802C4620&);
    virtual ~Class_802C4620();
    u8 data[8];
    s32 type;
    u8 details[12];
    Class_802A9810 Destination() const;
    s32 Action(u32 index) const;
};

struct Class_802A9B30 {
    Class_802A9B30(const Class_802A9B30&);

    virtual ~Class_802A9B30() {}

    const void* record;
    u32 index;
    Class_802C4620 At(u32 index) const;
};

struct Class_802A9B18 {
    explicit Class_802A9B18(s32 id);

    virtual ~Class_802A9B18() {}

    const void* records;
    bool Empty() const;
    Class_802A9B30 At(u32 index) const;
};

extern "C" ResidentSave* GetResidentSave(Resident*);

extern "C" {
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
void BindRouteMapData(void*, const IdResource*);
void SetRouteMap(void*, s32);
u32 FindRoutePointOffset(const void*, s32);
Vec GetRoutePointPosition(const PathNode*);
}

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

    Class_802A8EA8(s32 room, const Vec& position) : map(0) {
        SetRouteMap(this, MapForRoom(room, &position));
    }

    s32 Select(s32 id, const IdHistory* history) const;
};

struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}

    Vec start;
    Vec end;
    f32 distance;

    Class_802A00C8() : start(unitZ), end(unitZ), distance(0.0f) {
        BeginTurnTowardPoint(this, &unitZ, &origin, &unitZ);
    }
};

struct Class_802A97C0 : ResidentAction {
    virtual ~Class_802A97C0();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    Class_802A00C8 path;
    explicit Class_802A97C0(Resident* actor);
};

static inline void SetPosition(Vec& dest, const Vec& point) {
    dest.x = point.x;
    dest.y = point.y;
    dest.z = point.z;
}

static inline Vec Reverse(const Vec& target, const Vec& position) {
    Vec delta;
    PSVECSubtract(&target, &position, &delta);
    PSVECScale(&delta, &delta, -1.0f);
    PSVECAdd(&position, &delta, &delta);
    return delta;
}

static inline void CopyPosition(Vec& target, Vec source) {
    SetPosition(target, source);
}

Class_802A97C0::Class_802A97C0(Resident* actor) : ResidentAction(11, actor) {
    ResidentSave* save = GetResidentSave(resident);
    Class_802A9B18 choices(resident->id);
    if (!choices.Empty()) {
        Class_802C4620 entry(choices.At(Field<u8>(save, 0x26)).At(Field<u8>(save, 0x27)));
        Class_802A9810 destination(entry.Destination());
        Vec position = Field<Vec>(resident, 0x4C);
        Vec target = Field<Vec>(resident, 0x58);
        PSVECScale(&target, &target, 2.0f);
        PSVECAdd(&position, &target, &target);
        switch (destination.type) {
        case 2: {
            s32 room;
            s32 id = destination.Location();
            if (id != 0) {
                room = resident->room;
                Class_802A8EA8 map(room, position);
                SetPosition(target,
                            GetRoutePointPosition(map.NodeAt(FindRoutePointOffset(&map, map.Select(id, NULL)))));
            }
            break;
        }
        case 1: {
            CopyPosition(target, destination.Position());
            break;
        }
        }
        if (destination.reverse) {
            SetPosition(target, Reverse(target, position));
        }
        BeginTurnTowardPoint(&path, &target, &position, &Field<Vec>(resident, 0x58));
    }
}
#endif
