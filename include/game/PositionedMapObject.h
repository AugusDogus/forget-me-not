#ifndef GAME_POSITIONED_MAP_OBJECT_H
#define GAME_POSITIONED_MAP_OBJECT_H

#include "game/FieldActor.h"
#include "game/MapObject.h"

// The console's LinkedMapObject reads the pose at a fixed offset from the
// complete actor. The native compiler places it in the ItemGroup59 base.
struct PositionedMapObject : LinkedMapObject {
    PositionedMapObject() : actor(NULL) { pose = NULL; }
    ItemGroup59* actor;

    s32 Kind() { return actor->room; }
    Vec* Position() { return &actor->position; }
    Vec* Heading() { return &actor->direction; }
};

#endif
