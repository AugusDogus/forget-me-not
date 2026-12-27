#include "game/CropSave.h"
#include "game/SaveDataManager.h"

#include <array>
#include <cassert>
#include <cstring>

extern "C" {
s32 SetCropPlotState(CropSave*, s32);
s32 SetPreviousCropPlotState(CropSave*, s32);
void AgeTreeFruitSlots(CropSave*);
}

namespace {
struct CropStream : SaveStream {
    // 27 scalar bytes, two 16-bit masks and 32 retail fruit slots.
    std::array<u8, 31 + 32 * 8> bytes{};
    u32 position = 0;

    void run(SaveRecord& crop, Mode operation) {
        mode = operation;
        position = 0;
        crop.Transfer(this);
        assert(position == bytes.size());
    }

    void Transfer(void* data, u32 length) override {
        assert(length <= bytes.size() - position);
        if (mode == Write) std::memcpy(bytes.data() + position, data, length);
        if (mode == Read) std::memcpy(data, bytes.data() + position, length);
        position += length;
    }

    void TransferBits(PackedArray* bits) override { Transfer(bits->Data(), bits->Size()); }
    void TransferInt(s32* value) override { Transfer(value, sizeof(*value)); }
    void Peek(void*, u32) override { assert(false); }
};
} // namespace

int main() {
    CropSave plots[210];
    for (auto& plot : plots) {
        assert(plot.seed == 0 && plot.stage == -1);
        assert(plot.flags.Data() == plot.flags.storage);
        assert(plot.previous.Data() == plot.previous.storage);
        for (const auto& slot : plot.slots)
            assert(slot.type == 0 && slot.location == 0 && slot.age == 0);
    }

    auto& source = plots[209];
    source.seed = 271;
    assert(SetCropPlotState(&source, 24) == 24);
    assert(SetPreviousCropPlotState(&source, 23) == 23);
    assert(source.seed == 271 && source.field07 == 24 && source.field08 == 23);
    source.flags.storage[0] = 0x41;
    source.previous.storage[1] = 0x82;
    for (u32 i = 0; i < 32; ++i) {
        auto& slot = source.slots[i];
        slot.type = i % 6;
        slot.location = 31 - i;
        slot.age = 321 + i;
    }

    CropStream stream;
    stream.run(source, SaveStream::Measure);
    stream.run(source, SaveStream::Write);
    const auto original = stream.bytes;
    for (u32 i = 0; i < 32; ++i) {
        auto* bytes = stream.bytes.data() + 31 + 8 * i;
        const CropSlotData& data = source.slots[i];
        assert(std::memcmp(bytes, &data, 4) == 0);
        u32 table;
        std::memcpy(&table, bytes + 4, sizeof(table));
        assert(table == 0x80297CCC);
        std::memset(bytes + 4, 0xff, 4);
    }

    auto& restored = plots[0];
    stream.run(restored, SaveStream::Read);
    assert(restored.seed == 271 && restored.field07 == 24 && restored.field08 == 23);
    assert(restored.flags.Get(6) && restored.previous.Get(9));
    stream.run(restored, SaveStream::Write);
    assert(stream.bytes == original);
    AgeTreeFruitSlots(&restored);
    assert(restored.slots[0].age == 321 && restored.slots[1].age == 323);
    assert(restored.slots[5].age == 0 && restored.slots[31].age == 353);
}
