#include "game/MapWorld.h"
#include "game/MapContacts.h"
#include "game/CollisionEdge.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/List.inl"
#include "game/MapCondition.h"
#include "game/MapResources.h"
#include "game/VectorMath.h"

extern "C" double atan2(double y, double x);
#ifdef AWL_HOST
#include "game/Scene.h"
#else
extern void* gSceneController;
#endif
extern s32 groundKind;
extern const f32 defaultGroundHeight;

struct MapConditionMask {
    u32 condition;
    u32 mask;
};

Vec worldNorth = axisNorth;
Vec worldSouth = axisSouth;
Vec worldWest = axisWest;
Vec worldEast = axisEast;
MapConditionMask roomSurfaces[] = {
    {0xA1, 0x0001}, {0x9E, 0x0002}, {0xEC, 0x0004}, {0xEB, 0x2000},
    {0x8D, 0x1000}, {0x8A, 0x0800}, {0x11, 0x0400}, {0x17, 0x0200},
    {0x18, 0x0040}, {0x19, 0x0080}, {0x1A, 0x0010}, {0x1B, 0x0100},
    {0x1F, 0x0008}, {0x20, 0x0020},
};

Vec triggerStart;
Vec triggerEnd;
MapObjectList mapObjects;
MapObjectList linkedMapObjects;
MapObjectList extraMapObjects;

MapWorld::MapWorld() : Singleton<MapWorld, &gMapWorld>(this) {
    gMapResources = new ("MapCollision.cpp", 225) MapResources;
    Reset();
    new ("MapCollision.cpp", 231) MapContacts;
}

inline MapContacts::~MapContacts() {}

MapContacts::MapContacts() : Singleton<MapContacts, &gMapContacts>(this) {
    Clear();
}

CollisionRecord* MapWorld::Collision(u32 index, s32 group) {
    return gMapResources->Collision(index, group);
}

void MapWorld::LoadField() {
    gMapResources->LoadAll();
    gMapResources->Open("jimen-camera.col", 1);
    gMapResources->Open("mapjump.col", 5);
    groundKind = 10;
}

s32 MapWorld::GroundForRoom(s32 room) {
#ifdef AWL_HOST
    if (room == gSceneController->currentMode) {
#else
    if (room == Field<s32>(gSceneController, 0x68)) {
#endif
        return groundKind;
    }
    switch (room) {
    case 1: return 10;
    case 7: return 11;
    case 9: return 12;
    default: return 18;
    }
}

void MapWorld::ClearObjects() {
    mapObjects.ClearLinks();
}

void MapWorld::Attach(MapObject* object) {
    mapObjects.Append(object);
}

void MapWorld::Detach(MapObject* object) {
    object->MapObjectLink::Detach();
}

void MapWorld::ClearLinked() {
    linkedMapObjects.ClearLinks();
}

void MapWorld::Attach(LinkedMapObject* object) {
    linkedMapObjects.Append(object);
}

void MapWorld::Detach(LinkedMapObject* object) {
    object->MapObjectLink::Detach();
}

void MapWorld::ClearExtra() {
    extraMapObjects.ClearLinks();
}

void MapWorld::AppendExtra(MapObjectLink* link) {
    extraMapObjects.Append(link);
}

static inline void MoveAmongObjects(bool* hit, MapObjectList& list, Vec* result, s32 room,
                                    const Vec* from, const Vec* to, MapObjectBase* ignore,
                                    u32 mode, f32 radius, bool deflect = false) {
    if (!deflect) {
        u32 flags = mode;
        Mtx world, inverse;
        Vec point;
        CopyVector(&point, to);
        MapObjectLink* it = list.head.next;
        MapObjectBase* object;
        bool moved = false;
        for (; it != &list.tail; it = it->next) {
            object = it->value;
            if (object == ignore || !object->enabled || room != object->Kind()) {
                continue;
            }
            if (object->options & 2) {
                object->Matrices(world, inverse);
                CollisionRecord* record = object->Collision();
                moved |= record->MoveTransformed(&point, from, &point, CollisionRecord::AllSurfaces,
                                                 flags, world, inverse, NULL, radius);
            } else if (object->options & 1) {
                moved |= PushOutsideXZ(&point, object->Position(), &point, radius + object->radius);
            }
            if (moved) {
                flags |= 1;
            }
        }
        CopyVector(result, &point);
        *hit = moved;
        return;
    }

    // Deflection adjusts the destination without setting a contact bit.
    if (from->x == to->x && from->z == to->z) {
        CopyVector(result, to);
        *hit = false;
        return;
    }
    Vec point = *to;
    MapObjectLink* it = list.head.next;
    for (; it != &list.tail; it = it->next) {
        MapObjectBase* object = it->value;
        if (object == ignore || !object->enabled || room != object->Kind()) {
            continue;
        }
        Vec center = *object->Position();
        DeflectXZ(from, &point, &center, &point, radius + object->radius);
    }
    CopyVector(result, &point);
    *hit = false;
}

extern "C" void ResolveFieldMovement(MapWorld* world, Vec* result, const Vec* from, const Vec* to) {
    Vec point;
    CopyVector(&point, to);
    u32 flags = 0;
#ifdef AWL_HOST
    s32 room = gSceneController->currentMode;
#else
    s32 room = Field<s32>(gSceneController, 0x68);
#endif
    if (world->MoveInField(&point, from, &point, 0, 0, 0.3f)) {
        flags |= 1;
    }
    bool moved;
    MoveAmongObjects(&moved, mapObjects, &point, room, from, &point, NULL, flags, 0.3f);
    if (moved) {
        flags |= 1;
    }
    MoveAmongObjects(&moved, linkedMapObjects, &point, room, from, &point, NULL, flags, 0.3f);
    gMapResources->Data(groundKind)->Constrain(result, from, &point, true, 0.0f);
}

static inline bool HitsExtraObjects(MapObjectBase* object, const Vec* to) {
    Mtx world, inverse;
    Vec result;
    s32 room = object->Kind();
    Vec position = *to;
    Vec heading = *object->Heading();
    PSMTXRotRad(world, 'y', static_cast<f32>(atan2(heading.x, heading.z)));
    PSMTXTransApply(world, world, position.x, position.y, position.z);
    PSMTXInverse(world, inverse);

    MapObjectLink* it = extraMapObjects.head.next;
    for (; it != &extraMapObjects.tail; it = it->next) {
        MapObjectBase* other = it->value;
        if (other == object || !other->enabled) {
            continue;
        }
        s32 otherRoom = other->Kind();
        Vec center = *other->Position();
        if (otherRoom == room) {
            if (object->Collision()->MoveTransformed(
                    &result, &center, &center, CollisionRecord::AllSurfaces, 0,
                    world, inverse, NULL, other->radius)) {
                return true;
            }
        }
    }
    return false;
}

static inline bool MoveInRoom(Vec* result, s32 room, const Vec* from, const Vec* to,
                              u32 flags, u32 mask, f32 radius) {
    u32 surfaces;
    CollisionRecord* record = gMapResources->RoomCollision(room);
    if (!record) {
        CopyVector(result, to);
        return false;
    }
    surfaces = 0;
    for (u32 i = 0; i < sizeof(roomSurfaces) / sizeof(roomSurfaces[0]); ++i) {
        if (MapCondition(roomSurfaces[i].condition)) {
            surfaces |= roomSurfaces[i].mask;
        }
    }
    if (mask & 0x600) {
        surfaces |= 0x8000;
    }
    return record->Move(from, to, result, surfaces, flags, NULL, radius);
}

u32 MapWorld::Resolve(Vec* result, s32 room, const Vec* from, const Vec* to, MapObjectBase* object,
                      u32 mode, f32 radius, u32 mask) {
    Vec point;
    CopyVector(&point, to);
    u32 contact = 0;
#ifdef AWL_HOST
    if ((mask & 0x80) && room != gSceneController->currentMode) {
#else
    if ((mask & 0x80) && room != Field<s32>(gSceneController, 0x68)) {
#endif
        CopyVector(result, &point);
        result->y = defaultGroundHeight;
        return 0;
    }
    if (mask & LinkedContact) {
        bool moved;
        MoveAmongObjects(&moved, linkedMapObjects, &point, room, from, &point, object, mode,
                         radius, (mask & 0x10) != 0);
        if (moved) {
            mode |= 1;
            contact |= LinkedContact;
        }
    }
    if (mask & ExtraContact) {
        if (object && (object->options & 2)) {
            // A moving mesh tests its original destination against the extra objects.
            if (HitsExtraObjects(object, to)) {
                CopyVector(&point, from);
                mode |= 1;
                contact |= LinkedContact;
            }
        } else {
            bool moved;
            MoveAmongObjects(&moved, extraMapObjects, &point, room, from, &point, object,
                             mode, radius);
            if (moved) {
                mode |= 1;
                contact |= ExtraContact;
            }
        }
    }

    s32 ground = GroundForRoom(room);
    if (ground != 18) {
        bool moved;
        if (mask & 0x20) {
            moved = gMapResources->Data(ground)->Constrain(
                &point, from, &point, !(mask & 0x800), radius);
        } else {
            moved = gMapResources->Data(ground)->Constrain(
                &point, from, &point, !(mask & 0x800), 0.0f);
        }
        if (moved) {
            contact |= GroundContact;
        }
    } else {
        point.y = defaultGroundHeight;
    }

    bool adjustHeight = false;
    if (room == 1 && (mask & GroundContact)) {
        if (MoveInField(&point, from, &point, mode & ~1, mask, radius)) {
            contact |= GroundContact;
            adjustHeight = true;
        }
    }
    if (room != 1 && (mask & GroundContact)) {
        if (MoveInRoom(&point, room, from, &point, mode & ~1, mask, radius)) {
            const u32 blocked = GroundContact | LinkedContact;
            if ((contact & blocked) == blocked) {
                point.x = from->x;
                point.z = from->z;
            }
            contact |= GroundContact;
            adjustHeight = true;
        }
    }
    if (mask & ObjectContact) {
        bool moved;
        MoveAmongObjects(&moved, mapObjects, &point, room, from, &point, NULL, mode & ~1, radius);
        if (moved) {
            contact |= ObjectContact;
            adjustHeight = true;
        }
    }
    CopyVector(result, &point);
    if (adjustHeight && !(mask & 0x800)) {
        s32 kind = GroundForRoom(room);
        result->y = kind != 18 ? gMapResources->Data(kind)->Height(result) : defaultGroundHeight;
    }
    return contact;
}

template struct ListNode<MapObjectBase>;
template struct IntrusiveList<MapObjectBase>;
