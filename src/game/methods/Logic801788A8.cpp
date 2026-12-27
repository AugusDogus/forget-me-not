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
        // The original allocator expects a trailing block.
        bool available = next->IsFree();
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

void* MemoryArena::Allocate(u32 bytes, const char* file, s32 line) {
    if (bytes == 0) {
        return NULL;
    }
    const u32 aligned = (bytes + 31) & ~31U;
    ArenaBlock* block = first;
    ArenaBlock* remainder;
    void* result = NULL;
    for (; block; block = block->next) {
        if (block->IsFree()) {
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
    } else {
        GameDebugReport("Memory.cpp", 0x4D7, "allocate error\nfile:%s\nline:%d\nsize:%d\n", file,
                        line, aligned);
    }
    return result;
}

inline void MemoryArena::ReleaseBlock(ArenaBlock* const& block, ArenaBlock* const& previous) {
    if (block != NULL) {
        // Merging can replace the links of either neighbor.
        ArenaBlock* after = block->next;
        ArenaBlock* unused = spare;
        ArenaBlock* before = previous;
        spare = block->Release(before, unused);
        if (last == block) {
            last = previous;
        } else if (last == after) {
            last = block;
        }
    }
}

void MemoryArena::Release(void* address) {
    if (address == NULL) {
        return;
    }
    ArenaBlock* block;
    ArenaBlock* previous;
    Find(address, &block, &previous);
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
    ArenaBlock* block;
    Find(address, &block, NULL);
    if (!block) {
        return false;
    }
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

ArenaBlock::~ArenaBlock() {}

HighBlock::~HighBlock() {}

LowBlock::~LowBlock() {}

MemoryArena::~MemoryArena() {}

HighBlock::HighBlock() {}

LowBlock::LowBlock() {}
