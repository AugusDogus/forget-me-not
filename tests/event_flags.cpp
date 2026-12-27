#include <cassert>
#include <cstring>

#include "game/EventFlags.h"
#include "game/FrameEvents.h"
#include "save_stream.h"

GameClock* gClock;

// Retail links the event bit subscripts to PriorityMask::operator[].
template <u32 bytes> PriorityBit EventBits<bytes>::operator[](u32 index) {
    return PriorityBit(PackedArray::operator[](index));
}

template PriorityBit EventBits<64>::operator[](u32);

struct EventStream : SaveBuffer<16 + 128 + 64 + 8 + 4 + 512> {
    void TransferBits(PackedArray* bits) override {
        const u32 lengths[] = {16, 128, 64, 8, 4};
        assert(calls < 5 && bits->Size() == lengths[calls]);
        Transfer(bits->Data(), bits->Size());
    }
};

static void checkSaveAndReset() {
    EventFlags flags;
    flags.story.Set(27);
    flags.story.Set(36);
    assert(CountPendingBirdHatches(&flags) == 0);
    flags.story.Set(28);
    flags.story.Set(35);
    assert(CountPendingBirdHatches(&flags) == 2);
    flags.completed.Set(1023);
    flags.active.Set(511);
    flags.greetings.Set(48);
    flags.pending.Set(31);
    for (int i = 0; i < 128; ++i) flags.counters[i] = i + 1;

    EventStream stream;
    flags.Serialize(&stream);
    assert(stream.calls == 6 && stream.cursor == sizeof(stream.bytes));
    assert(std::memcmp(stream.bytes + 220, flags.counters, sizeof(flags.counters)) == 0);

    flags.Clear();
    const PackedArray* groups[] = {&flags.story, &flags.completed, &flags.active,
                                   &flags.greetings, &flags.pending};
    for (auto group : groups) {
        for (u32 i = 0; i < group->count; ++i) assert(group->Get(i) == 0);
    }
    for (int i = 0; i < 128; ++i) assert(flags.counters[i] == (i < 72 ? 0 : i + 1));

    EventFlags restored;
    stream.Rewind();
    restored.Serialize(&stream);
    assert(CountPendingBirdHatches(&restored) == 2);
    assert(restored.completed.Test(1023) && restored.active.Test(511));
    assert(restored.greetings.Test(48) && restored.pending.Test(31));
    for (int i = 0; i < 128; ++i) assert(restored.counters[i] == i + 1);
}

static void checkAdvance(void (*advance)(EventFlags*), u32 season, u32 day) {
    gClock->Set(0, 0, season, day, 6, 0, 0);
    EventFlags flags;
    flags.active.FillBytes(0xff);
    flags.counters[31] = flags.counters[62] = 7;
    flags.counters[32] = -1;
    flags.counters[61] = 3;
    advance(&flags);

    for (int i = 0; i < 72; ++i) {
        int expected = i < 30 ? 1 : 0;
        if (i == 31 || i == 62) expected = 7;
        if (i == 61) expected = 4;
        assert(flags.counters[i] == expected);
    }
    for (u32 i = 0; i < 512; ++i) {
        bool daily = i < 158;
        bool seasonal = day == 0 && i >= 160 && i < 190;
        bool yearly = day == 0 && season == 0 && i >= 192 && i < 222;
        assert(flags.active.Test(i) == !(daily || seasonal || yearly));
    }
}

int main() {
    GameClock clock;
    checkSaveAndReset();
    checkAdvance(AdvanceDiaryEventFlags, 0, 1);
    checkAdvance(AdvanceDiaryEventFlags, 1, 0);
    checkAdvance(AdvanceChapterEventFlags, 0, 0);
}
