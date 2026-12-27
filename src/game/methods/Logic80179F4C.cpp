#include "game/Memory.h"

struct RingBuffer {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    bool ownsSlots;
    bool ownsStorage;
    u16 head;
    u16 tail;

    bool Contains(const u8* p) const {
        if ((size_t)storage <= (size_t)p && ((size_t)p - (size_t)storage) % stride == 0 &&
            ((size_t)p - (size_t)storage) / stride < capacity) {
            return true;
        }
        return false;
    }
};

extern "C" {
void ReleaseRingBufferStorage(RingBuffer*);

void InitializeRingBuffer(RingBuffer* self, u8** slots, u32 capacity, u32 stride, u8* storage) {
    ReleaseRingBufferStorage(self);
    self->slots = slots == 0 ? new ("RingBuffer.cpp", 250) u8*[capacity] : slots;
    self->capacity = capacity;
    self->ownsSlots = slots == 0;
    self->stride = stride;
    self->storage = storage == 0 ? new ("RingBuffer.cpp", 254) u8[stride * capacity] : storage;
    self->ownsStorage = storage == 0;
    u8* p = self->storage;
    for (u32 i = 0; i < capacity; ++i) {
        self->slots[i] = p;
        p += stride;
    }
    self->head = 0;
    self->tail = 0;
}

u32 CountFreeRingBufferSlots(RingBuffer* self) {
    u32 count;
    if (self->tail == self->head) {
        count = self->slots[self->head] == 0 ? 0 : self->capacity;
    } else {
        count = self->tail - self->head;
        if (self->tail < self->head) {
            count += self->capacity;
        }
    }
    return count;
}

u8* GetAllocatedRingBufferSlot(RingBuffer* self, u32 index) {
    u8* result = 0;
    u8** freeSlots = new ("RingBuffer.cpp", 346) u8*[self->capacity];
    for (u32 i = 0; i < self->capacity; ++i) {
        freeSlots[i] = 0;
    }
    for (u32 i = 0; i < self->capacity; ++i) {
        if (self->slots[i]) {
            freeSlots[(self->slots[i] - self->storage) / self->stride] = self->slots[i];
        }
    }
    for (u32 i = 0; i < self->capacity; ++i) {
        if (!freeSlots[i] && index-- == 0) {
            result = self->storage + self->stride * i;
            break;
        }
    }
    delete[] freeSlots;
    return result;
}

u8* AllocateRingBufferSlot(RingBuffer* self) {
    u8* p = self->slots[self->head];
    self->slots[self->head] = 0;
    if (p && self->capacity <= ++self->head) {
        self->head = 0;
    }
    return p;
}

bool FreeRingBufferSlot(RingBuffer* self, u8* p) {
    if (!p) {
        return true;
    }
    if (self->slots[self->tail]) {
        return false;
    }
    if (!self->Contains(p)) {
        return false;
    }
    self->slots[self->tail] = p;
    if (self->capacity <= ++self->tail) {
        self->tail = 0;
    }
    return true;
}
}
