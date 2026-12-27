#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Location.h"
#include "game/Directions.h"
#include "game/IdMapController.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

extern "C" {
extern u8* gSaveGame;
extern void* gSceneController;
ResidentSave* GetResidentSave(Resident*);
void PlayResidentStateMotion(Resident*, s32, s32);
bool TryAcquireResidentRouteSearchLock(Resident*);
IdHistory* GetResidentMapHistory(Resident*);
void ReserveResidentMapKey(Resident*, s32, u32);
bool IsMapPathBlocked(MapWorld*, s32, const Vec*, const Vec*);
void BindRouteMapData(void*, const IdResource*);
void SetRouteMap(void*, s32);
s32 ResolveLocationTargetActor(s32, s32, const Vec*);
u32 GetPathNodeByteOffset(u32);
Vec GetRoutePointPosition(const PathNode*);
}

struct Class_802A9AC4 {
    s32 type;

    virtual ~Class_802A9AC4() {}

    Resident* resident;

    Class_802A9AC4(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

struct Class_802A8EB4 {
    virtual ~Class_802A8EB4() {}

    const IdResource* resource;

    Class_802A8EB4() : resource(NULL) {
        BindRouteMapData(this, NULL);
    }

    const IdResource* Info() const;
    const PathNode* NodeAt(u32 offset) const;
    const IdPair* PairAt(u32 offset) const;
    u32 PairCount() const;
    u32 FindOffset(u32 nodeOffset) const;
};

struct Class_802A8EA8 : Class_802A8EB4 {
    virtual ~Class_802A8EA8() {}

    s32 map;

    Class_802A8EA8(s32 room, const Vec& position) : map(0) {
        SetRouteMap(this, MapForRoom(room, &position));
    }
};

struct Class_802A96C8 {
    virtual ~Class_802A96C8() {}

    u8 data[0x24];
    Class_802A96C8(const Class_802A8EA8*, const Vec&);
    void Reset(const Class_802A8EA8*, const Vec&);
};

struct Class_802A96EC {
    virtual ~Class_802A96EC();
    u8 data[0x84];
    Class_802A96EC(const Class_802A8EA8*);
};

struct Class_802A8E9C {
    explicit Class_802A8E9C(s32 location);

    virtual ~Class_802A8E9C() {}

    const void* record;
    u32 Flags() const;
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

struct Class_802A9690 : Class_802A9AC4 {
    virtual ~Class_802A9690();
    RoomAction action;
    s32 state;
    s32 key;
    Vec target;
    s32 index;
    s32 next;
    Class_802A8EA8 map;
    Class_802A96C8 search;
    Class_802A96EC path;

    Class_802A9690(Resident* actor, const ActionArgs& args);
};

Class_802A9690::Class_802A9690(Resident* actor, const ActionArgs& args)
    : Class_802A9AC4(2, actor), action(args.room), state(0), key(-1), target(origin), index(-1),
      next(2), map(actor->room, Field<Vec>(actor, 0x4C)), search(NULL, origin), path(NULL) {
    u8* save;
    s32 location;
    u32 value;
    s32 current;
    u32 offset;
    PlayResidentStateMotion(resident, 0, 0);
    if (!(action.flags & 4)) {
        s32 room = resident->room;
        Vec position = Field<Vec>(resident, 0x4C);
        position.y = 0.0f;
        save = gSaveGame;
        GetResidentSave(resident);
        location = action.location;
        s32 id = ResolveLocationTargetActor(location, room, &position);
        if (id != -1) {
            state = 4;
            if (!TryAcquireResidentRouteSearchLock(resident)) {
                return;
            }
            if (room == Field<s32[65]>(save, 0x2A290)[id] &&
                room == Field<s32>(gSceneController, 0x68)) {
                Vec dest = Field<Vec>(save + id * sizeof(Vec), 0x29C78);
                dest.y = 0.0f;
                Vec direction = Field<Vec>(save + id * sizeof(Vec), 0x29F84);
                if (PSVECMag(&direction) != 0.0f) {
                    MapWorld* world = gMapWorld;
                    PSVECNormalize(&direction, &direction);
                    PSVECScale(&direction, &direction, 1.567f);
                    PSVECAdd(&dest, &direction, &dest);
                    dest.y = 0.0f;
                    if (world->OnGround(&position) && world->OnGround(&dest)) {
                        if (PSVECSquareDistance(&dest, &position) >= 1.0f) {
                            for (u32 i = 0; i < map.Info()->nodeCount; ++i) {
                                Vec node = GetRoutePointPosition(map.NodeAt(i * sizeof(PathNode)));
                                if (PSVECSquareDistance(&node, &dest) <= 0.25f) {
                                    offset = map.FindOffset(GetPathNodeByteOffset(i));
                                    if (offset != map.PairCount() * sizeof(IdPair)) {
                                        const IdPair* pair = map.PairAt(offset);
                                        current = map.map;
                                        IdHistory* history = GetResidentMapHistory(resident);
                                        value = pair->key;
                                        if (!history->Contains(current, value)) {
                                            CopyVector(&dest, &node);
                                            ReserveResidentMapKey(resident, map.map, value);
                                        } else {
                                            return;
                                        }
                                    }
                                }
                            }
                        }
                        if (!IsMapPathBlocked(world, room, &position, &dest)) {
                            Vec* points = &Field<Vec>(resident, 0x358);
                            CopyVector(points, &position);
                            CopyVector(points + 1, &dest);
                            Field<u32>(resident, 0x148) = 2;
                            index = id;
                            next = 1;
                        }
                    }
                }
            }
        } else if (Class_802A8E9C(location).Flags() != 0) {
            state = 1;
            next = 0;
            search.Reset(&map, Field<Vec>(resident, 0x4C));
            if (!TryAcquireResidentRouteSearchLock(resident) && action.flags & 1) {
                state = 4;
                next = 2;
                return;
            }
        } else {
            state = 4;
            next = 2;
        }
    } else {
        state = 4;
        next = 1;
    }
}
