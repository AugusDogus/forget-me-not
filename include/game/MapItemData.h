#ifndef GAME_MAP_ITEM_DATA_H
#define GAME_MAP_ITEM_DATA_H

#include "game/SaveRecord.h"
#include "dolphin/types.h"

struct MapItemDataManager : SaveRecord {
    MapItemDataManager();
    virtual ~MapItemDataManager();
    virtual void Transfer(void*);
    s32 count;
};

#endif
