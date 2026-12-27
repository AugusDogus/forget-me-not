#include "libc.h"
#include "arena.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

void* __memcpy(void* dest, const void* src, u32 size) {
    return std::memcpy(dest, src, size);
}

void AwlGameAssert(const char* path, s32 line, const char* condition) {
    std::fprintf(stderr, "Game assertion failed in %s at line %ld: %s\n",
                 path, static_cast<long>(line), condition);
    std::abort();
}

// The game is compiled without exception handling. The third argument is
// only needed to unwind a partially constructed array on an exception.
void __construct_array(void* ptr, ArrayCallback construct, ArrayCallback, s32 size, s32 count) {
    auto* element = static_cast<u8*>(ptr);
    for (s32 i = 0; i < count; ++i, element += size) construct(element, 1);
}

void __destroy_arr(void* ptr, ArrayCallback destroy, s32 size, s32 count) {
    auto* start = static_cast<u8*>(ptr);
    while (count > 0) destroy(start + std::size_t(--count) * size, -1);
}

void __destroy_new_array(void* ptr, ArrayCallback destroy) {
    if (!ptr) return;
    // NMWException.cp places the element size and count in the first two
    // words of a 16-byte header. Only CodeWarrior allocations have this ABI.
    auto* header = static_cast<u8*>(ptr) - 16;
    if (destroy) {
        s32 fields[2];
        std::memcpy(fields, header, sizeof(fields));
        __destroy_arr(ptr, destroy, fields[0], fields[1]);
    }
    AwlGameDeleteArray(header);
}
