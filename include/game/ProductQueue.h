#ifndef GAME_PRODUCT_QUEUE_H
#define GAME_PRODUCT_QUEUE_H

#include "dolphin/types.h"
#include "game/SaveEntry.h"

// The milking room discards the oldest product if the next write reaches the head.
struct ProductQueue : virtual SaveEntry {
    enum { Capacity = 40 };
    ProductQueue() { Clear(); }
    virtual ~ProductQueue() {}
    virtual void Serialize(void*);
    void Clear();

    s32 values[Capacity];
    s8 head;
    s8 tail;
};

extern "C" {
s32 EnqueueLivestockProduct(ProductQueue*, s32 item);
s32 DequeueLivestockProduct(ProductQueue*);
s32 PeekLivestockProduct(const ProductQueue*);
}

#endif
