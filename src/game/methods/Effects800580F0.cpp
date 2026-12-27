#include "game/ProductQueue.h"

extern "C" s32 EnqueueLivestockProduct(ProductQueue* queue, s32 item) {
    s32 retained = 1;
    if (queue->head == static_cast<s8>((queue->tail + 1) % ProductQueue::Capacity)) {
        retained = 0;
        queue->head = (queue->head + 1) % ProductQueue::Capacity;
    }
    queue->values[queue->tail] = item;
    queue->tail = (queue->tail + 1) % ProductQueue::Capacity;
    return retained;
}
