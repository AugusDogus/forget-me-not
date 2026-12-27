#include "game/Memory.h"
#include "dolphin/os.h"

// The allocator uses both ends of the same cache-line-aligned arena.
void Memory::Initialize() {
    unsigned char* start = static_cast<unsigned char*>(OSGetArenaLo());
    unsigned char* end = static_cast<unsigned char*>(OSGetArenaHi());

    const unsigned long mask = 31;
    unsigned char* lo = reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned long>(start) + mask) & ~mask);
    unsigned long size = (end - lo) & ~mask;
    unsigned char* hi = lo + size;
    OSSetArenaLo(hi);
    InitializeWithArena(lo, size, hi, size);
}
