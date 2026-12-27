#include <cassert>
#include <cstring>

#include "game/FrameEvents.h"
#include "game/RecordPlayerSelection.h"
#include "game/ScheduleController.h"
#include "save_stream.h"

GameClock* gClock;

static void checkChoices() {
    ScheduleController schedule;
    assert(schedule.nextSeason.ticks == 0xffffffff);
    assert(!schedule.state.active && schedule.state.previous == -1);
    assert(schedule.state.nextHalfSeason.ticks == 0xffffffff);
    assert(schedule.state.eventEnd.ticks == 0xffffffff);
    for (const ScheduleChoice& choice : schedule.choices) {
        assert(choice.skill == -1 && choice.variant == -1);
    }

    schedule.choices[0] = {0, 0};
    schedule.choices[1] = {3, 1};
    schedule.choices[2] = {ScheduleChoice::General, 2};
    const s32 firstOption[] = {190, 190, 190, 211, 232, 232};
    const s32 firstMessage[] = {228, 228, 228, 249, 270, 270};
    const s32 offsets[] = {0, 10, 20};
    GameTime time;
    for (u32 chapter = 0; chapter < 6; ++chapter) {
        // A zero threshold would let the schedule use an unselected runner-up.
        assert(static_cast<u32>(childRankThresholds[chapter].runnerUp) > 0);
        time.Set(chapter, 0, 0, 0, 0, 0, 0);
        for (s32 choice = 0; choice < 3; ++choice) {
            assert(GetChildScheduleOptionId(&schedule, choice, &time) == firstOption[chapter] + offsets[choice]);
            assert(GetChildScheduleMessageId(&schedule, choice, &time) == firstMessage[chapter] + offsets[choice]);
        }
    }
}

static void checkSave() {
    ScheduleController schedule;
    schedule.choices[0] = {5, 0};
    schedule.choices[1] = {2, 1};
    schedule.choices[2] = {4, 2};
    schedule.nextSeason.ticks = 999;
    schedule.state.active = true;
    schedule.state.previous = 113;
    schedule.state.nextHalfSeason.ticks = 456;
    schedule.state.eventEnd.ticks = 789;
    schedule.state.seen.storage[0] = 1;
    schedule.state.seen.storage[1] = 2;

    PackedSaveBuffer<43> buffer;
    schedule.Serialize(&buffer);
    assert(buffer.cursor == 43 && buffer.calls == 7);
    const s32 prefix[] = {5, 0, 2, 1, 4, 2, 999};
    const s32 events[] = {113, 456, 789};
    assert(!std::memcmp(buffer.bytes, prefix, sizeof(prefix)));
    assert(buffer.bytes[28] == 1);
    assert(!std::memcmp(buffer.bytes + 29, events, sizeof(events)));
    assert(buffer.bytes[41] == 1 && buffer.bytes[42] == 2);

    ScheduleController restored;
    buffer.Rewind();
    restored.Serialize(&buffer);
    assert(restored.choices[1].skill == 2 && restored.choices[1].variant == 1);
    assert(restored.nextSeason.ticks == 999);
    assert(restored.state.active && restored.state.previous == 113);
    assert(restored.state.nextHalfSeason.ticks == 456 && restored.state.eventEnd.ticks == 789);
    assert(restored.state.seen.Get(0) && restored.state.seen.Get(9));
}

static void checkRecordSelection() {
    RecordPlayerSelection selection;
    assert(selection.recordIndex == 10 && selection.enabled);
    selection.recordIndex = -1;
    selection.enabled = false;
    SaveBuffer<5> stream;
    selection.Transfer(&stream);
    assert(stream.calls == 2 && stream.cursor == 5 && stream.bytes[4] == 0);

    RecordPlayerSelection restored;
    stream.Rewind();
    restored.Transfer(&stream);
    assert(restored.recordIndex == -1 && !restored.enabled);
}

int main() {
    static_assert(sizeof(ScheduleChoice) == 8, "Seasonal choice save stride");
    checkChoices();
    checkSave();
    checkRecordSelection();
}
