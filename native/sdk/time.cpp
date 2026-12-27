#include "sdk/os.h"

#include <algorithm>
#include <cstring>

namespace {

// Minigame tasks reserve an opaque, potentially unaligned 0x30 bytes.
struct Stopwatch {
    const char* name{};
    OSTime total{}, minimum{0xffffffff}, maximum{}, last{};
    u32 hits{};
    BOOL running{};
};
static_assert(sizeof(Stopwatch) == 0x30);

Stopwatch read(const void* storage) {
    Stopwatch watch;
    std::memcpy(&watch, storage, sizeof(watch));
    return watch;
}

void store(void* storage, const Stopwatch& watch) {
    std::memcpy(storage, &watch, sizeof(watch));
}

} // namespace

extern "C" {

void OSInitStopwatch(void* storage, const char* name) { store(storage, {.name = name}); }
void OSResetStopwatch(void* storage) { OSInitStopwatch(storage, read(storage).name); }

void OSStartStopwatch(void* storage) {
    auto watch = read(storage);
    watch.last = OSGetTime();
    watch.running = TRUE;
    store(storage, watch);
}

void OSStopStopwatch(void* storage) {
    auto watch = read(storage);
    if (!watch.running) return;
    const auto interval = OSGetTime() - watch.last;
    watch.total += interval;
    watch.minimum = std::min(watch.minimum, interval);
    watch.maximum = std::max(watch.maximum, interval);
    ++watch.hits;
    watch.running = FALSE;
    store(storage, watch);
}

OSTime OSCheckStopwatch(void* storage) {
    const auto watch = read(storage);
    return watch.total + (watch.running ? OSGetTime() - watch.last : 0);
}

} // extern "C"
