#include "game/EventCommands.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/SaveDataManager.h"
#include "game/SaveGame.h"
#include "sdk/boot.h"

#include <array>
#include <cassert>
#include <cstring>

extern "C" void InitializeFirstChapterSave();

namespace {
template <u32 Size> struct InventoryStream : SaveStream {
    std::array<u8, Size> bytes{};
    u32 position = 0;

    void run(SaveEntry& entry, Mode operation) {
        mode = operation;
        position = 0;
        entry.Serialize(this);
        assert(position == Size);
    }

    void Transfer(void* data, u32 length) override {
        assert(length <= Size - position);
        if (mode == Write) std::memcpy(bytes.data() + position, data, length);
        if (mode == Read) std::memcpy(data, bytes.data() + position, length);
        position += length;
    }

    void TransferInt(s32*) override { assert(false); }
    void TransferBits(PackedArray*) override { assert(false); }
    void Peek(void*, u32) override { assert(false); }
};

template <u32 Size> void roundTrip(SaveEntry& original, SaveEntry& restored) {
    InventoryStream<Size> stream;
    stream.run(original, SaveStream::Measure);
    stream.run(original, SaveStream::Write);
    const auto bytes = stream.bytes;
    stream.run(restored, SaveStream::Read);
    stream.bytes.fill(0);
    stream.run(restored, SaveStream::Write);
    assert(stream.bytes == bytes);
}

void checkCommands(SaveGame& save) {
    AwlCreateEraseManager("inventory", 1);
    EventInterpreter event;
    event.shift = 0;
    const auto command = [&](s32 id, s32 item = 0, s32 amount = 0) {
        EventArgs args{};
        args.values[0].integer = item;
        args.values[1].integer = amount;
        assert(DispatchEventCommand(&event, id, &args) == 0);
        assert(event.depth == 1);
        event.Drop();
        return event.stack[1];
    };
    assert(command(194) == 3000);
    assert(command(83, 0x4F6) == 1);
    assert(command(211, FirstSeed, 3) == 1);
    assert(command(83, FirstSeed) == 3);
    assert(command(212, FirstSeed, -1) == 1);
    assert(command(216, FirstSeed) == 1);
    // Command 79 routes gifts according to the item table's group bits.
    assert(command(79, 6) == 1 && save.foodStock.Quantity(6) == 1);
    assert(command(85) == 6 && save.foodStock.Empty());
    assert(command(79, 1272) == 1 && save.toolRack.HasItem(1272));
}
} // namespace

int main() {
    alignas(32) static u8 arena[1024 * 1024]{};
    // A newly allocated inventory can reuse memory from the previous scene.
    std::memset(arena, 0xa5, sizeof(arena));
    Memory::InitializeWithArena(arena, sizeof(arena), arena + sizeof(arena), sizeof(arena));
    GameClock clock;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    TaskManager tasks;
    SaveGame save;
    InitializeFirstChapterSave();
    assert(save.money.amount.value == 3000);
    assert(save.rucksack.Quantity(0x4F6) == 1);
    assert(save.shelf.Count() == 2);
    assert(save.shelf.Quantity(FirstSeed) == 2);
    assert(save.shelf.Quantity(0x51B) == 1);
    assert(save.toolRack.flags[15] == 0x80);
    for (int slot : {7, 5, 1}) assert(save.toolRack.flags[slot] == 0x81);

    Rucksack bag;
    // 350 four-byte items and 1875 two-byte page indices.
    roundTrip<5150>(save.rucksack, bag);
    assert(bag.Count(0) == 1 && bag.Count(5) == 1);
    assert(bag.FindPosition(0x4F6, 5) == 0);
    bag.Swap(5, 0, 74);
    s32 item, quantity;
    bag.Read(&item, &quantity, 5, 74);
    assert(item == 0x4F6 && quantity == 1);
    assert(bag.Change(item, -1));
    assert(bag.Empty() && bag.Slot(5, 74) == -1 && bag.Slot(0, 0) == -1);
    assert(save.rucksack.Quantity(0x4F6) == 1);

    ShelfStorage shelf;
    InventoryStream<1080 * 4> empty;
    empty.run(shelf, SaveStream::Write);
    for (u8 byte : empty.bytes) assert(byte == 0);
    roundTrip<1080 * 4>(save.shelf, shelf);
    shelf.Swap(0, 1079);
    shelf.Read(&item, &quantity, 1079);
    assert(item == FirstSeed && quantity == 2);
    assert(shelf.Change(FirstSeed, 97, -1));
    assert(!shelf.Change(FirstSeed, 1, -1));
    assert(shelf.Quantity(FirstSeed) == 99 && save.shelf.Quantity(FirstSeed) == 2);

    ProductStorage products;
    assert(save.productStorage.Change(1, 3, 49));
    roundTrip<50 * 4>(save.productStorage, products);
    assert(products.FindSlot(1) == 49 && products.Quantity(1) == 3);
    SavedTools rack;
    roundTrip<22>(save.toolRack, rack);
    assert(rack.flags[15] == 0x80 && rack.flags[7] == 0x81);
    assert(HasTool(0x4F6) && HasTool(0x4DE));
    checkCommands(save);
}
