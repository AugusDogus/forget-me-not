#ifndef GAME_STORED_MAP_ITEM_H
#define GAME_STORED_MAP_ITEM_H

#include "game/Directions.h"
#include "game/FrameEvents.h"

extern "C" void UnsetGameTime(GameTime*);

struct StoredMapItem {
    s32 id;
    s32 room;
    Vec position;
    Vec rotation;
    GameTime expiry;

    StoredMapItem() : id(0), room(0), position(origin), rotation(origin) {
        UnsetGameTime(&expiry);
    }

#ifdef AWL_HOST
    StoredMapItem(s32 id, s32 room, const Vec& position, const Vec& rotation, const GameTime& expiry)
        : id(id), room(room), position(position), rotation(rotation), expiry(expiry) {}

    StoredMapItem(s32 id, s32 room, const Vec& position, const Vec& rotation)
        : id(id), room(room), position(position), rotation(rotation) {
        UnsetGameTime(&expiry);
    }
#endif

    ~StoredMapItem() {
        id = 0;
        room = 0;
        position = origin;
        rotation = origin;
        UnsetGameTime(&expiry);
    }
};

struct StoredDrop {
    s32 id;
    s32 room;
    Vec position;
    u32 stamp;

    StoredDrop() : id(0), room(0), position(origin), stamp(gClock->ticks * 8 - 1) {}

#ifdef AWL_HOST
    StoredDrop(s32 id, s32 room, const Vec& position, s32 index)
        : id(id), room(room), position(position), stamp(gClock->ticks * 8 + index % 8) {}
#endif

    ~StoredDrop() {
        id = 0;
        room = 0;
        position = origin;
        stamp = 0;
    }
};

#endif
