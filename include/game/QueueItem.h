#ifndef GAME_QUEUE_ITEM_H
#define GAME_QUEUE_ITEM_H

#include "game/List.h"

struct QueueItem : ListNode<QueueItem> {
    QueueItem();

    u32 marked;
    u32 queue;
};

#endif
