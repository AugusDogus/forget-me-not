#ifndef WLP2_ROOM_COLLISION_H
#define WLP2_ROOM_COLLISION_H

#include "game/FieldActor.h"
#include "game/MapObject.h"

struct RoomCollision : MapObjectBase {
    RoomCollision() : pose(NULL) {}
    virtual ~RoomCollision();

    void Attach();
    void Detach();
    s32 Kind() { return pose->room; }
    Vec* Position() { return &pose->position; }
    Vec* Heading() { return &pose->direction; }
    void Matrices(Mtx world, Mtx inv);
    s32 ContactActorId() const { return pose->id; }

    PositionedActor* pose;
};

struct RoomActorPlacement {
    s32 map;
    Vec position;
    Vec heading;
};

#endif
