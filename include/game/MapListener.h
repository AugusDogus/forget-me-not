#ifndef GAME_MAP_LISTENER_H
#define GAME_MAP_LISTENER_H

#include "game/List.h"

struct MapListener : ListNode<MapListener> {
    MapListener();
    virtual ~MapListener();
    virtual void Open();
    virtual void Close();
};

#endif
