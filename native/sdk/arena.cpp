#include "arena.h"

#include "dolphin/os.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {
// The original low and high heaps share one region. Leave headroom for
// native pointers and vtables. Untouched pages stay uncommitted.
alignas(32) unsigned char arena[64 * 1024 * 1024];
void* low = arena;
void* high = arena + sizeof(arena);

void checkBounds(void* first, void* last) {
    const auto start = reinterpret_cast<std::uintptr_t>(arena);
    const auto lo = reinterpret_cast<std::uintptr_t>(first);
    const auto hi = reinterpret_cast<std::uintptr_t>(last);
    if (lo < start || lo > hi || hi > start + sizeof(arena)) {
        std::fprintf(stderr, "Invalid game arena bounds [%p, %p). Check the memory reservation.\n",
                     first, last);
        std::abort();
    }
}
} // namespace

extern "C" void* OSGetArenaLo() { return low; }
extern "C" void* OSGetArenaHi() { return high; }

extern "C" void OSSetArenaLo(void* address) {
    checkBounds(address, high);
    low = address;
}

extern "C" void OSSetArenaHi(void* address) {
    checkBounds(low, address);
    high = address;
}

extern "C" void FreeHighArenaBlock(void*);

extern "C" void AwlGameDelete(void* address) {
    FreeHighArenaBlock(address);
}

extern "C" void AwlGameDeleteArray(void* address) {
    FreeHighArenaBlock(address);
}
