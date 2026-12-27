#include <cassert>

#include "game/CropItem.h"
#include "game/SeedMaker.h"
#include "save_stream.h"

static void checkBatch(const CropRecord* crops) {
    SeedMaker maker;
    for (int i = 0; i < 12; ++i) {
        assert(IsSeedMakerSlotEmpty(&maker, i));
        assert(!IsSeedMakerSlotReady(&maker, i));
        assert(!StartSeedMakerSlot(&maker, i, NoItem));
        assert(!StartSeedMakerSlot(&maker, i, 6));
        assert(StartSeedMakerSlot(&maker, i, crops[i].produce));
        assert(!StartSeedMakerSlot(&maker, i, crops[(i + 1) % 12].produce));
    }

    SeedMaker restored;
    SeedMaker* current = &maker;
    for (int hour = 0; hour <= 60; ++hour) {
        if (hour == 17) {
            SaveBuffer<72> stream;
            maker.Serialize(&stream);
            assert(stream.calls == 1 && stream.cursor == sizeof(stream.bytes));
            stream.Rewind();
            restored.Serialize(&stream);
            assert(stream.calls == 1 && stream.cursor == sizeof(stream.bytes));
            current = &restored;
        }
        bool finishes = false;
        for (int i = 0; i < 12; ++i) {
            const CropRecord& crop = crops[i];
            int duration = crop.kind == 1 ? 60 : 36;
            int remaining = hour < duration ? duration - hour : 0;
            int stage = remaining ? 1 + hour / (duration / 3) : 0;
            assert(GetSeedMakerProgressStage(current, i) == stage);
            assert(GetSeedMakerTimeRemaining(current, i) == remaining);
            assert(!IsSeedMakerSlotEmpty(current, i));
            assert(IsSeedMakerSlotReady(current, i) == (remaining == 0));
            assert(GetSeedMakerItem(current, i) == (remaining ? crop.produce : crop.seed));
            s32 id = -1, count = -1;
            assert(ReadSeedMakerOutput(current, &id, &count, i) == (remaining == 0));
            assert(id == (remaining ? -1 : crop.seed));
            assert(count == (remaining ? -1 : 2));
            if (remaining == 1) finishes = true;
        }
        assert(AdvanceSeedMaker(current) == finishes);
    }
}

int main() {
    static_assert(sizeof(SeedMakerSlot) == 6, "Slot layout in save files");
    for (int row = 1; row <= 252; row += 12) checkBatch(&cropTable[row]);

    SeedMaker maker;
    s32 id = -1, quantity = -1;
    for (int index = -1; index <= 12; index += 13) {
        assert(!StartSeedMakerSlot(&maker, index, 31));
        assert(!IsSeedMakerSlotEmpty(&maker, index));
        assert(GetSeedMakerItem(&maker, index) == NoItem);
        assert(GetSeedMakerTimeRemaining(&maker, index) == 0);
        assert(GetSeedMakerProgressStage(&maker, index) == 0);
        assert(!ReadSeedMakerOutput(&maker, &id, &quantity, index));
        assert(SetSeedMakerOutput(&maker, FirstSeed, 1, index) == 0);
    }
    assert(id == -1 && quantity == -1);
    assert(!AdvanceSeedMaker(&maker));
    assert(StartSeedMakerSlot(&maker, 11, 31));
    FinishAllSeedMakerSlots(&maker);
    for (int i = 0; i < 11; ++i) assert(IsSeedMakerSlotEmpty(&maker, i));
    assert(ReadSeedMakerOutput(&maker, &id, &quantity, 11));
    assert(id == FirstSeed && quantity == 2);
    SetSeedMakerOutput(&maker, id, 1, 11);
    assert(ReadSeedMakerOutput(&maker, &id, &quantity, 11) && quantity == 1);
    SetSeedMakerOutput(&maker, NoItem, 0, 11);
    assert(IsSeedMakerSlotEmpty(&maker, 11));
    assert(!ReadSeedMakerOutput(&maker, &id, &quantity, 11));
    assert(StartSeedMakerSlot(&maker, 11, 31));
}
