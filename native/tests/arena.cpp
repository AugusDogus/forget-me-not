#include "sdk/arena.h"
#include "dolphin/os.h"
#include "game/Memory.h"

#include <cassert>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>

extern "C" {
void FreeLowArenaBlock(void*);
bool IsAddressInLowArenaBlock(void*, u8*);
bool CheckArenaFragmentation();
void* PlacementNew(u32, void*);
extern u32 lowArenaAllocationCount;
extern u32 highArenaAllocationCount;
}

namespace {
struct Probe {
    int value = 42;
};

void checkPlatform() {
    auto* lo = static_cast<u8*>(OSGetArenaLo());
    auto* hi = static_cast<u8*>(OSGetArenaHi());
    assert(hi > lo && hi - lo >= 4096);
    assert(reinterpret_cast<std::uintptr_t>(lo) % 32 == 0);
    assert(reinterpret_cast<std::uintptr_t>(hi) % 32 == 0);
    OSSetArenaLo(lo + 1);
    OSSetArenaHi(hi - 1);
    Memory::Initialize();
    assert(OSGetArenaLo() == hi - 32 && OSGetArenaHi() == hi - 1);

    auto host = std::make_unique<Probe>();
    auto* low = static_cast<u8*>(Allocate(33, "arena", 1));
    auto* high = new ("arena", 2) Probe;
    auto* array = new ("arena", 3) u8[33];
    assert(low == lo + 32 && reinterpret_cast<u8*>(high) == hi - 64);
    assert(array == hi - 128 && high->value == 42);
    assert(IsAddressInLowArenaBlock(low, low + 63));
    assert(!IsAddressInLowArenaBlock(low, low + 64));
    assert(!IsAddressInLowArenaBlock(array, array));
    assert(PlacementNew(sizeof(Probe), low) == low);
    auto* placed = new (low) Probe;
    assert(placed->value == 42);
    placed->~Probe();
    assert(lowArenaAllocationCount == 1 && highArenaAllocationCount == 2);
    host.reset();
    assert(highArenaAllocationCount == 2);
    high->~Probe();
    AwlGameDelete(high);
    assert(CheckArenaFragmentation());
    AwlGameDeleteArray(array);
    FreeLowArenaBlock(low);
    assert(!CheckArenaFragmentation());
    assert(lowArenaAllocationCount == 0 && highArenaAllocationCount == 0);
}

void checkSharedSpace() {
    alignas(32) u8 bytes[128]{};
    Memory::InitializeWithArena(bytes, sizeof(bytes), bytes + sizeof(bytes), sizeof(bytes));
    auto* low = Allocate(64, "arena", 4);
    auto* high = new ("arena", 5) u8[64];
    assert(low == bytes && high == bytes + 64);
    high[0] = 0x51;
    assert(!Allocate(1, "arena", 6));
    assert(!(new ("arena", 7) Probe));
    assert(high[0] == 0x51 && lowArenaAllocationCount == 1 && highArenaAllocationCount == 1);
    FreeLowArenaBlock(low);
    AwlGameDeleteArray(high);
    assert(!Allocate(0, "arena", 8));
    assert(!Allocate(std::numeric_limits<u32>::max(), "arena", 9));
    assert(!::operator new(std::numeric_limits<std::size_t>::max(), "arena", 10));
    assert(lowArenaAllocationCount == 0 && highArenaAllocationCount == 0);

    // An exact fit consumes the final block, with no remaining free sentinel.
    auto* whole = Allocate(sizeof(bytes), "arena", 11);
    assert(whole == bytes);
    FreeLowArenaBlock(whole);
    assert(!IsAddressInLowArenaBlock(whole, bytes));
    auto* all = new ("arena", 12) u8[sizeof(bytes)];
    assert(all == bytes);
    AwlGameDeleteArray(all);
}
} // namespace

int main() {
    checkPlatform();
    checkSharedSpace();
}
