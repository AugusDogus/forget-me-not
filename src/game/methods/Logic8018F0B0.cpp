#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/RouteSearch.h"

extern "C" {
RouteQueue* RemoveLastPathEntries(RouteQueue*, u32);

const PathRecord* GetPathEntry(RouteQueue* path, u32 index) { return &path->At(index); }
PathRecord* GetMutablePathEntry(RouteQueue* path, u32 index) { return &path->At(index); }
const u32* GetPathNodeOffset(PathBlocks<u32>* path, u32 index) { return &path->At(index); }
u32* GetMutablePathNodeOffset(PathBlocks<u32>* path, u32 index) { return &path->At(index); }

PathRecord* CopyPathEntry(PathRecord* dest, const PathRecord* src) {
    *dest = *src;
    return dest;
}
}

PathRecord PopPathEntry(RouteQueue* path) {
    PathRecord last = path->At(path->count - 1);
    RemoveLastPathEntries(path, 1);
    return last;
}

extern "C" u32 FindPathEntryIndex(RouteQueue* path, const PathRecord& entry, u8 reverse) {
    for (u32 i = 0; i < path->count; ++i) {
        u32 index = reverse ? path->count - 1 - i : i;
        if (path->At(index).point == entry.point) return index;
    }
    return path->count + 1;
}
#else
extern "C" {
void __construct_array(void*, void (*)(void*, s32), void (*)(void*, s32), s32, s32);
void ConstructRouteLink(void*, s32);
void RemoveLastPathEntries(void*, u32);
}

struct PathEntry {
    u32 node;
    f32 cost;
    u8 links[8];

    void copyFrom(const PathEntry& entry) {
        node = entry.node;
        cost = entry.cost;
        __construct_array(links, &ConstructRouteLink, NULL, 1, 8);
        for (u32 i = 0; i < 8; ++i) {
            links[i] = entry.links[i];
        }
    }
};

template <class T> struct PathArray {
    struct Block {
        void* vtable;
        Block* next;
        T items[64];
    };

    void* vtable;
    u32 first;
    u32 count;
    u32 blocks;
    Block* head;

    T* at(u32 index) const {
        u32 adjusted = index + first;
        u32 blockIndex = adjusted / 64;
        u32 item = adjusted % 64;
        Block* block = head;
        for (u32 i = 0; i < blockIndex; ++i) {
            block = block->next;
        }
        return &block->items[item];
    }
};

extern "C" {
const PathEntry* GetPathEntry(const PathArray<PathEntry>* path, u32 index) {
    return path->at(index);
}

PathEntry* GetMutablePathEntry(PathArray<PathEntry>* path, u32 index) {
    return path->at(index);
}

const u32* GetPathNodeOffset(const PathArray<u32>* nodes, u32 index) {
    return nodes->at(index);
}

u32* GetMutablePathNodeOffset(PathArray<u32>* nodes, u32 index) {
    return nodes->at(index);
}

PathEntry* CopyPathEntry(PathEntry* dest, const PathEntry* src) {
    dest->copyFrom(*src);
    return dest;
}

void PopPathEntry(PathEntry* result, PathArray<PathEntry>* path) {
    PathEntry last;
    last.copyFrom(*path->at(path->count - 1));
    RemoveLastPathEntries(path, 1);
    result->copyFrom(last);
}

u32 FindPathEntryIndex(const PathArray<PathEntry>* path, const PathEntry* entry, bool reverse) {
    if (path->count) {
        if (reverse) {
            for (u32 i = path->count; i != 0; --i) {
                if (entry->node == path->at(i - 1)->node) {
                    return i - 1;
                }
            }
        } else {
            for (u32 i = 0; i < path->count; ++i) {
                if (entry->node == path->at(i)->node) {
                    return i;
                }
            }
        }
    }
    return path->count + 1;
}
}
#endif

struct PathScore {
    f32 distance;
    u32 index;

    static bool Before(const PathScore& a, const PathScore& b, bool ascending) {
        if (ascending)
            return a.distance < b.distance;
        return b.distance < a.distance;
    }

    static void Swap(PathScore& a, PathScore& b) {
        f32 distance = a.distance;
        u32 index = a.index;
        a.distance = b.distance;
        a.index = b.index;
        b.distance = distance;
        b.index = index;
    }
};

struct PathScores {
    void* vtable;
    u32 count;
    PathScore items[8];
};

extern "C" void SortPathScoreRange(PathScores* scores, u32 start, u32 end, bool ascending) {
    u32 count = end - start + 1;
    if (count <= 1)
        return;
    if (count <= 5) {
        u32 stop = end - 1;
        for (u32 i = start; i <= stop; ++i) {
            PathScore& a = scores->items[i];
            for (u32 j = i + 1; j <= end; ++j) {
                PathScore& b = scores->items[j];
                if (PathScore::Before(b, a, ascending))
                    PathScore::Swap(a, b);
            }
        }
        return;
    }

    PathScore pivot = scores->items[count / 2 + start];
    u32 i = start;
    u32 j = end;
    for (;;) {
        while (PathScore::Before(scores->items[i], pivot, ascending))
            ++i;
        while (PathScore::Before(pivot, scores->items[j], ascending))
            --j;
        if (i >= j)
            break;
        PathScore::Swap(scores->items[i], scores->items[j]);
        ++i;
        --j;
    }
    if (i > start)
        SortPathScoreRange(scores, start, i - 1, ascending);
    if (i < end)
        SortPathScoreRange(scores, i, end, ascending);
}
