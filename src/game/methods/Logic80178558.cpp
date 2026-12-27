#include "game/Memory.h"

struct Arena;
struct Block;

extern "C" {
void InitializeMemoryArena(Arena*, u8*, u32, Block*, u16);
void* AllocateMemoryArenaBlock(Arena*, u32, const char*, s32);
extern Block lbl_802FC8C4[];
extern Arena lowMemoryArena;
extern Block lbl_802FD4FC[];
extern Arena highMemoryArena;

bool arenasFragmented;
bool lowArenaFragmented;
bool highArenaFragmented;
u32 lowArenaAllocationCount;
u32 lbl_80349490;
u32 highArenaAllocationCount;
u32 peakHighArenaAllocationCount;
}

static inline u8* ArenaBase(u8* hi, u32 size) {
    hi -= size;
    return hi;
}

void Memory::InitializeWithArena(u8* lo, u32 loSize, u8* hi, u32 hiSize) {
    const size_t mask = 31;
    u8* start = reinterpret_cast<u8*>((reinterpret_cast<size_t>(lo) + mask) & ~mask);
    loSize -= start - lo;
    InitializeMemoryArena(&lowMemoryArena, start, loSize & ~mask, lbl_802FC8C4, 128);
    lowArenaAllocationCount = 0;
    lbl_80349490 = 0;

    u8* bottom = ArenaBase(hi, hiSize);
    u8* endStart = reinterpret_cast<u8*>((reinterpret_cast<size_t>(start) + mask) & ~mask);
    hiSize -= endStart - bottom;
    hiSize &= ~mask;
    InitializeMemoryArena(&highMemoryArena, endStart + hiSize, hiSize, lbl_802FD4FC, 4096);
    highArenaAllocationCount = 0;
    peakHighArenaAllocationCount = 0;
}

void* Allocate(u32 size, const char* file, s32 line) {
#ifndef AWL_HOST
    if (lbl_80349490 < ++lowArenaAllocationCount) {
        lbl_80349490 = lowArenaAllocationCount;
    }
#endif
    return AllocateMemoryArenaBlock(&lowMemoryArena, size, file, line);
}

extern "C" void* AllocateHighArenaBlock(u32 size, const char* file, s32 line) {
#ifndef AWL_HOST
    if (peakHighArenaAllocationCount < ++highArenaAllocationCount) {
        peakHighArenaAllocationCount = highArenaAllocationCount;
    }
#endif
    return AllocateMemoryArenaBlock(&highMemoryArena, size, file, line);
}

extern "C" void* AllocateArrayBlock(u32 size, const char* file, s32 line) {
    return Allocate(size, file, line);
}

#ifdef AWL_HOST
// The host C++ library owns standard placement new.
extern "C" void* PlacementNew(u32, void* storage) {
#else
void* operator new(size_t, void* storage) {
#endif
    return storage;
}
