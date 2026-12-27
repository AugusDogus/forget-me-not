#ifndef GAME_PATHBLOCKS_H
#define GAME_PATHBLOCKS_H

#include "game/Memory.h"

#ifdef AWL_HOST
struct RouteStep {
    u32 point;
    f32 cost;
};

struct RouteLink {
    u8 bits;
    int State() const { return bits >> 5; }
    int Index() const { return bits & 31; }
    void Select() { bits |= 0x40; }
    void Skip() { bits |= 0x60; }
};

struct PathRecord : RouteStep {
    RouteLink links[8];
    PathRecord() : RouteStep(), links() {}
};
#else
struct PathRecord {
    u32 node;
    f32 cost;
    u8 links[8];

    PathRecord();

    PathRecord& operator=(const PathRecord& rhs) {
        node = rhs.node;
        cost = rhs.cost;
        for (u32 i = 0; i < 8; ++i) {
            links[i] = rhs.links[i];
        }
        return *this;
    }
};
#endif

struct ArrayBlock {
    static void* operator new(size_t, const char*, s32);
    static void operator delete(void*);

    virtual ~ArrayBlock() {}
};

template <class T> struct PathBlock : ArrayBlock {
    enum { Capacity = 64 };

    PathBlock() : next(NULL) {}

    virtual ~PathBlock();
    PathBlock* next;
    T items[Capacity];
};

template <class T> PathBlock<T>::~PathBlock() {
    if (next) {
        delete next;
    }
}

template <class T> struct PathBlocks {
    PathBlocks() : offset(0), count(0), blocks(0), first(NULL) {}
    virtual ~PathBlocks() { Clear(); }
    void Clear();
    u32 offset, count, blocks;
    PathBlock<T>* first;

    void Append(const T& value);

#ifdef AWL_HOST
    u32 Size() const { return count; }
    void Reset() { offset = count = 0; }
#endif

    T& At(u32 index) {
        u32 adjusted = index + offset;
        u32 blockIndex = adjusted / PathBlock<T>::Capacity;
        u32 item = adjusted % PathBlock<T>::Capacity;
        PathBlock<T>* block = first;
        for (u32 i = 0; i < blockIndex; ++i) {
            block = block->next;
        }
        return block->items[item];
    }
};

template <class T> void PathBlocks<T>::Clear() {
    if (first) {
        delete first;
        first = NULL;
    }
    offset = 0;
    count = 0;
    blocks = 0;
}

#endif
