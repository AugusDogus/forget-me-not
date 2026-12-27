#ifndef GAME_MAP_ITEM_ACTOR_H
#define GAME_MAP_ITEM_ACTOR_H

#include "game/FieldActor.h"

struct MapItemActor : PositionedActor, ListNode<MapItemActor> {
    bool field84;
    bool field85;

    explicit MapItemActor(s32 id) : PositionedActor(id, 5, 0), field84(false), field85(false) {}
    virtual ~MapItemActor();
};

#endif
