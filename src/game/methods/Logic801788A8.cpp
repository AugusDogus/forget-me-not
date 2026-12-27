#include "game/Memory.h"
#include "game/Debug.h"
#include "dolphin/os.h"

struct ArenaBlock {
    enum State { Unused, Free, Used, Marked };

    u8* base;
    u32 size;
    ArenaBlock* next;
    State state;
    u32 stamp;

    ArenaBlock() {
        Reset(NULL);
    }

    virtual ~ArenaBlock();
    virtual void* Take(bool marked) = 0;
    virtual void* Split(u32 bytes, ArenaBlock* remainder, bool marked) = 0;

    virtual u8* Address() {
        return base;
    }

    void Reset(ArenaBlock* link) {
        base = NULL;
        size = 0;
        next = link;
        state = Unused;
    }

    void Set(u8* start, u32 bytes, ArenaBlock* link) {
        base = start;
        size = bytes;
        next = link;
        state = Free;
    }

    bool IsFree() const {
        return state == Free;
    }

    ArenaBlock* Release(ArenaBlock* previous, ArenaBlock* spare) {
        state = Free;
#ifdef AWL_HOST
        // An exact fit consumes the trailing free block.
        bool available = next && next->IsFree();
#else
        bool available = next->IsFree();
#endif
        ArenaBlock* head = available ? Merge(spare) : spare;
        if (previous && previous->IsFree()) {
            head = previous->Merge(head);
        }
        return head;
    }

    ArenaBlock* Merge(ArenaBlock* spare) {
        ArenaBlock* block = next;
        if (block == NULL) {
            return spare;
        }
        size += block->size;
        next = block->next;
        if (base == NULL) {
            base = block->base;
        }
        block->Reset(spare);
        return block;
    }
};

struct LowBlock : ArenaBlock {
    LowBlock();
    virtual ~LowBlock();

    virtual void* Take(bool marked) {
        state = !marked ? Used : Marked;
        return base;
    }

    virtual void* Split(u32 bytes, ArenaBlock* remainder, bool marked);
};

struct HighBlock : ArenaBlock {
    HighBlock();
    virtual ~HighBlock();

    virtual void* Take(bool marked) {
        state = !marked ? Used : Marked;
        return base - size;
    }

    virtual void* Split(u32 bytes, ArenaBlock* remainder, bool marked);

    virtual u8* Address() {
        return base - size;
    }
};

struct MemoryArena {
    u8* base;
    u32 size;
    ArenaBlock* blocks;
    u16 count;
    ArenaBlock* first;
    ArenaBlock* last;
    ArenaBlock* spare;
    bool marked;

    MemoryArena()
        : base(NULL), size(0), blocks(NULL), count(0), first(NULL), last(NULL), spare(NULL),
          marked(false) {}

    ~MemoryArena();

    void Reset();
    void* Allocate(u32 bytes, const char* file, s32 line);
    void Release(void* address);
    void ReleaseBlock(ArenaBlock* const& block, ArenaBlock* const& previous);
    ArenaBlock* Pop();
    void Find(void* address, ArenaBlock** match, ArenaBlock** previous);
    bool Contains(void* address, u8* point);
    bool Fragmented();
};

extern "C" {
LowBlock lowBlocks[128];
MemoryArena lowArena;
HighBlock highBlocks[4096];
MemoryArena highMemoryArena;
#ifdef AWL_HOST
extern u32 lowArenaAllocationCount;
extern u32 lbl_80349490;
#endif
extern u32 highArenaAllocationCount;
extern u32 peakHighArenaAllocationCount;
}

void* LowBlock::Split(u32 bytes, ArenaBlock* remainder, bool marked) {
    remainder->Set(base + bytes, size - bytes, next);
    size = bytes;
    next = remainder;
    state = !marked ? Used : Marked;
    remainder->stamp = stamp;
    return base;
}

void* HighBlock::Split(u32 bytes, ArenaBlock* remainder, bool marked) {
    u8* start = base - bytes;
    remainder->Set(start, size - bytes, next);
    size = bytes;
    next = remainder;
    state = !marked ? Used : Marked;
    remainder->stamp = stamp;
    return start;
}

void MemoryArena::Reset() {
    first = last = blocks;
    first->Reset(NULL);
    first->Set(base, size, NULL);
    spare = blocks + 1;
    ArenaBlock* block = spare;
    for (u32 i = 1; i < count - 1; ++i) {
        block->Reset(block + 1);
        ++block;
    }
    block->Reset(NULL);
}

#ifdef AWL_HOST
// Both lists cover the same arena. The last block of the opposing list
// bounds the shared space, including when that list has no free tail.
static bool Fits(const MemoryArena* arena, const ArenaBlock* block, u32 bytes) {
    const bool low = arena == &lowArena;
    const ArenaBlock* other = low ? highMemoryArena.last : lowArena.last;
    u8* limit = other->base;
    if (!other->IsFree()) {
        limit = low ? limit - other->size : limit + other->size;
    }
    return low ? block->base + bytes <= limit : block->base - bytes >= limit;
}
#endif

void* MemoryArena::Allocate(u32 bytes, const char* file, s32 line) {
    if (bytes == 0) {
        return NULL;
    }
#ifdef AWL_HOST
    if (bytes > ~31U) return NULL;
#endif
    const u32 aligned = (bytes + 31) & ~31U;
    ArenaBlock* block = first;
    ArenaBlock* remainder;
    void* result = NULL;
    for (; block; block = block->next) {
        if (block->IsFree()) {
#ifdef AWL_HOST
            if (block->size >= aligned && !Fits(this, block, aligned)) break;
#endif
            if (block->size == aligned) {
                result = block->Take(marked);
                break;
            } else if (block->size > aligned) {
                remainder = Pop();
                if (remainder != NULL) {
                    result = block->Split(aligned, remainder, marked);
                    if (last == block) {
                        last = remainder;
                    }
                    break;
                }
            }
        }
    }
    if (result != NULL) {
        block->stamp = OSGetTick();
#ifdef AWL_HOST
        // Count only successful allocations and releases on the host.
        u32& live = this == &lowArena ? lowArenaAllocationCount : highArenaAllocationCount;
        u32& peak = this == &lowArena ? lbl_80349490 : peakHighArenaAllocationCount;
        if (++live > peak) peak = live;
#endif
    } else {
        GameDebugReport("Memory.cpp", 0x4D7, "allocate error\nfile:%s\nline:%d\nsize:%d\n", file,
                        line, aligned);
    }
    return result;
}

inline void MemoryArena::ReleaseBlock(ArenaBlock* const& block, ArenaBlock* const& previous) {
    if (block != NULL) {
        // Merging can replace the links of either neighbor.
#ifndef AWL_HOST
        ArenaBlock* after = block->next;
#endif
        ArenaBlock* unused = spare;
        ArenaBlock* before = previous;
        spare = block->Release(before, unused);
#ifdef AWL_HOST
        // A three-way merge leaves the preceding free block as the new tail.
        ArenaBlock* merged = before && before->IsFree() ? before : block;
        if (!merged->next) last = merged;
#else
        if (last == block) {
            last = previous;
        } else if (last == after) {
            last = block;
        }
#endif
    }
}

void MemoryArena::Release(void* address) {
    if (address == NULL) {
        return;
    }
    ArenaBlock* block;
    ArenaBlock* previous;
    Find(address, &block, &previous);
#ifdef AWL_HOST
    if (!block || block->IsFree()) return;
    u32& live = this == &lowArena ? lowArenaAllocationCount : highArenaAllocationCount;
    --live;
#endif
    ReleaseBlock(block, previous);
}

ArenaBlock* MemoryArena::Pop() {
    ArenaBlock* result = spare;
    if (result) {
        spare = result->next;
    }
    return result;
}

void MemoryArena::Find(void* address, ArenaBlock** match, ArenaBlock** previous) {
    if (address == NULL) {
        return;
    }
    ArenaBlock* block = first;
    ArenaBlock* prev = NULL;
    for (; block; block = block->next) {
        if (block->Address() == address) {
            break;
        }
        prev = block;
    }
    if (match != NULL) {
        *match = block;
    }
    if (previous != NULL) {
        *previous = prev;
    }
}

// The address must name a non-null allocation.
bool MemoryArena::Contains(void* address, u8* point) {
#ifdef AWL_HOST
    if (!address) return false;
#endif
    ArenaBlock* block;
    Find(address, &block, NULL);
    if (!block) {
        return false;
    }
#ifdef AWL_HOST
    if (block->IsFree()) return false;
#endif
    u8* start = block->Address();
    u8* end = start + block->size;
    return start <= point && point < end;
}

bool MemoryArena::Fragmented() {
    ArenaBlock* block = first;
    bool wasFree = false;
    for (; block; block = block->next) {
        bool free = block->IsFree();
        if (!free && wasFree) {
            return true;
        }
        wasFree = free;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" void* AllocateHighArenaBlock(u32, const char*, s32);

void* operator new(size_t size, const char* file, long line) throw() {
    if (size > ~31U) return NULL;
    return AllocateHighArenaBlock(static_cast<u32>(size), file, static_cast<s32>(line));
}

void* operator new[](size_t size, const char* file, long line) throw() {
    return operator new(size, file, line);
}
#else
void* operator new(size_t size, const char* file, long line) {
    if (peakHighArenaAllocationCount < ++highArenaAllocationCount) {
        peakHighArenaAllocationCount = highArenaAllocationCount;
    }
    return highMemoryArena.Allocate(size, file, line);
}

void* operator new[](size_t size, const char* file, long line) {
    return operator new(size, file, line);
}

void operator delete(void* address) {
    if (address) {
        --highArenaAllocationCount;
    }
    highMemoryArena.Release(address);
}

void operator delete[](void* address) {
    operator delete(address);
}
#endif

ArenaBlock::~ArenaBlock() {}

HighBlock::~HighBlock() {}

LowBlock::~LowBlock() {}

MemoryArena::~MemoryArena() {}

HighBlock::HighBlock() {}

LowBlock::LowBlock() {}
