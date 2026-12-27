#include <cassert>
#include <cstring>

#include "game/CharacterProfile.h"
#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#include "game/ScheduleController.h"
#include "game/FrameEvents.h"
#include "game/IdMapController.h"
#include "save_stream.h"

GameClock* gClock;
static struct {
    u8 pad[0x27E54];
    s32 actor;
    u8 gap[8];
    u8 records;
} state;
static u8 flags[0x400];
void* gSaveGame = &state;
void* gRuntimeState = flags;
void* gMapWorldAlias;
static ProfileRecord record;
static s32 recordId;
static bool present;

extern "C" ProfileRecord* FindAnimalRecord(void* records, s32 id) {
    assert(records == &state.records);
    recordId = id;
    return present ? &record : NULL;
}

static void maps() {
    const IdPair pairs[] = {{4, 0}, {4, 10}, {8, 10}};
    ByKey key(4);
    ByValue value(10);
    assert(FindId<KeyColumn>(3, pairs, &key) == 0);
    assert(FindId<ValueColumn>(3, pairs, &value) == 4);
    assert(FindId<KeyColumn>(0, NULL, &key) == -1);
    IdMapController controller = {};
    assert(controller.Select(0x26, NULL) == -1);
    assert(controller.ValueForKey(0) == -1 && controller.KeyForValue(0) == -1);
    const s32 firstValue[] = {
        -1, 0, 3, 28, 31, 35, 37, 46, 50, 44, 40, 42, 51, 39,
        81, 82, 83, 61, 84, 86, 93, 97, 98, 99, 100, 103, 88, 62,
        64, 65, 66, 69, 77, 53, 55, 56, 58, 59, 104, 106, -1, 89,
        90, 92, 28, 28, 28, 31, 35, 39, 59, 106, 106, 106, 106, 106,
    };
    for (int i = 0; i < 56; ++i) {
        controller.map = i;
        s32 value = controller.ValueForKey(0x10000);
        assert(value == firstValue[i]);
        if (i == 0 || i == 40) {
            assert(controller.Select(0x26, NULL) == -1);
            assert(controller.KeyForValue(0) == -1);
        } else {
            assert(controller.KeyForValue(value) == 0x10000);
        }
    }
    controller.map = 1;
    for (s32 k = 0x10000; k < 0x10016; ++k) {
        s32 v = controller.ValueForKey(k);
        assert(v != -1 && controller.KeyForValue(v) == k);
    }
    assert(controller.ValueForKey(0x10001) == 4);
    assert(controller.ValueForKey(0x10016) == -1);
    controller.map = 3;
    assert(controller.ValueForKey(0x10000) == 28);
    assert(controller.KeyForValue(27) == -1);
}

static void history() {
    struct Resource {
        IdResource header;
        IdPair pairs[3];
    } resource = {};
    resource.header.offset = sizeof(IdResource);
    resource.header.count = 3;
    resource.pairs[0].key = 0x20007;
    resource.pairs[1].key = 0x30003;
    resource.pairs[2].key = 0x20009;

    IdMapController controller = {};
    controller.resource = &resource.header;
    controller.map = 1;
    IdHistory used = {};
    assert(used.Add(1, 0x20007) == 0);
    assert(used.Contains(1, 0x20007) && !used.Contains(2, 0x20007));
    assert(controller.Select(0x86, &used) == 0x20009);
    assert(used.Add(1, 0x20009) == 1);
    assert(controller.Select(0x86, &used) == -1);
    assert(controller.Select(0x87, &used) == 0x30003);
    assert(controller.Select(0x88, NULL) == -1);
    used.Remove(0);
    assert(controller.Select(0x86, &used) == 0x20007);
    assert(used.Add(1, 0) == 0);
    assert(controller.Select(0x53, &used) == -1);
    assert(controller.Select(0x53, NULL) == 0);
    assert(used.Add(1, 0x10000) == 2);
    assert(controller.Select(0x26, &used) == 0x10000);
    used.Clear();
    assert(!used.Contains(1, 0) && !used.Contains(0, 0xFFFFFFFF));
    for (u32 i = 0; i < IdHistory::Capacity; ++i) {
        assert(used.Add(2, i) == i);
    }
    assert(used.Add(2, 36) == IdHistory::Capacity);
    assert(!used.Contains(2, 36));
}

static void selection(GameClock& clock) {
    const int first[] = {0, 0, 3, 6, 9, 9};
    for (int chapter = 0; chapter < 6; ++chapter) {
        clock.Set(chapter, 0, 0, 0, 0, 0, 0);
        for (int actor = 2; actor <= 4; ++actor) {
            state.actor = actor;
            assert(CharacterProfile::Index(1) == first[chapter] + actor - 2);
        }
        assert(CharacterProfile::Index(6) == (chapter < 2 ? 16 : 17));
        assert(CharacterProfile::Index(36) == 48);
        for (int id = -1; id <= 37; ++id) {
            s32 index = CharacterProfile::Index(id);
            CharacterProfile p(id);
            if (id < 1 || (id >= 32 && id < 35) || id == 37) {
                assert(index == CharacterProfile::NoProfile);
                assert(p.Get(0) == 0 && p.Get(CharacterProfile::Average) == 0);
            } else {
                assert(index >= 0 && index < 49);
                u32 sum = 0;
                for (int i = 0; i < CharacterProfile::Width; ++i) {
                    assert(p.Get(i) == characterProfiles[index][i]);
                    if (i >= 35) {
                        sum += characterProfiles[index][i];
                    }
                }
                assert(p.Get(CharacterProfile::Average) == sum / 23);
            }
            assert(p.Get(CharacterProfile::Unused) == 0);
        }
    }
    CharacterProfile p(2);
    p.Select(0);
    assert(p.Get(1) == 0);
    p.Select(36);
    assert(p.Get(1) == characterProfiles[48][1]);
}

static void queries(GameClock& clock) {
    clock.ticks = 0;
    state.actor = 2;
    ResidentRecord owner;
    owner.AssignProfile(1);
    assert(owner.id == 1 && owner.savedValue == 50);
    assert(owner.ActorProfileValue() == 90);
    assert(owner.ConditionalProfileValue() == 0);
    flags[0x3F3] = 1;
    assert(owner.ConditionalProfileValue() == 30);
    flags[0x3F1] = 1;
    assert(owner.ConditionalProfileValue() == 50);
    assert(owner.FirstChapterValue12() == 30);
    clock.AddYears(1);
    assert(owner.FirstChapterValue12() == 0);
    assert(owner.RecordValue49() == 0 && recordId == 49);
    present = true;
    const int kinds[] = {-1, 0, 23, 24, 25, 26, 27, 28, 29, 30};
    const int indices[] = {60, 45, 45, 46, 47, 47, 44, 60, 50, 60};
    for (int i = 0; i < 10; ++i) {
        record.kind = kinds[i];
        assert(owner.RecordValue64() == owner.ProfileAt(indices[i]));
        assert(recordId == 64);
    }
    record.kind = 29;
    for (int i = -1; i <= 5; ++i) {
        record.subtype = i;
        int index = i < 0 || i > 4 ? 60 : i < 3 ? 50 : 51;
        assert(owner.RecordValue49() == owner.ProfileAt(index));
    }
    owner.AssignProfile(2);
    assert(owner.ProfileExcept2() == 0);
    state.actor = 3;
    assert(owner.ProfileExcept2() == owner.ProfileAt(30));
}

static void dailyRecords(GameClock& clock) {
    clock.Set(0, 0, 0, 8, 6, 0, 0);
    ResidentRecord resident;
    assert(resident.id == -1 && resident.mood == 50 && resident.energy == 1);
    assert(SetResidentMood(&resident, 0) == 1 && SetResidentMood(&resident, 101) == 100);
    assert(SetResidentEnergy(&resident, 0) == 1 && SetResidentEnergy(&resident, 100001) == 100000);
    for (int i = 0; i < 6; ++i) IncrementResidentTalkCount(&resident);
    assert(resident.dailyTalkCount == 5 && resident.talkCount == 5);

    resident.greeted = resident.statTopic = 1;
    resident.visited[2] = 17;
    resident.flags.FillBytes(0xff);
    resident.options.FillBytes(0xff);
    assert(resident.HasLocation(17));
    SetResidentReceivedItem(&resident, 64);
    ResetDailyResidentRecord(&resident);
    assert(!resident.greeted && !resident.statTopic && !resident.HasLocation(17));
    assert(!resident.flags.Get(1231) && resident.options.Get(7));
    assert(resident.dailyTalkCount == 0 && resident.talkCount == 5);
    assert(resident.previousItem == 64 && !resident.receivedItem);
    resident.talkCount = 199;
    IncrementResidentTalkCount(&resident);
    IncrementResidentTalkCount(&resident);
    assert(resident.talkCount == 200 && resident.dailyTalkCount == 1);

    clock.AddDays(2);
    ResetDailyResidentRecord(&resident);
    assert(resident.previousItem == 64);
    clock.AddDays(1);
    assert(clock.ticks == resident.itemExpiry.ticks);
    ResetDailyResidentRecord(&resident);
    assert(!resident.previousItem && resident.itemExpiry.ticks == 0xffffffff);
}

static void residentSave() {
    ResidentRecord source;
    SetSavedResidentTaskType(&source, 3);
    source.energy = 54321;
    source.mood = 62;
    source.visited[1] = 29;
    source.itemExpiry.ticks = 1;
    source.sleepTransition.ticks = 2;
    source.departure.ticks = 3;
    source.scheduleStart.ticks = 4;
    source.flags.storage[153] = 0x80;
    source.options.storage[0] = 0x40;
    PackedSaveBuffer<213> stream;
    source.Transfer(&stream);
    assert(stream.cursor == sizeof(stream.bytes) && stream.calls == 27);
    assert(stream.bytes[0] == 3 && stream.bytes[1] == 62);
    // Schedule start and departure appear in reverse order on the memory card.
    const u32 ticks[] = {1, 2, 4, 3};
    assert(std::memcmp(stream.bytes + 42, ticks, sizeof(ticks)) == 0);
    assert(stream.bytes[211] == 0x80 && stream.bytes[212] == 0x40);

    ResidentRecord restored;
    restored.id = 4;
    restored.actionSequence = 7;
    restored.actionStep = 2;
    stream.Rewind();
    restored.Transfer(&stream);
    assert(restored.taskType == 3 && restored.energy == 54321 && restored.HasLocation(29));
    assert(restored.flags.Get(1231) && restored.options.Get(6));
    assert(restored.id == 4 && restored.actionSequence == 7 && restored.actionStep == 2);
    state.actor = 2;
    restored.Reset(1);
    assert(restored.taskType == 0 && !restored.options.Get(6) && restored.flags.Get(1231));
    assert(restored.scheduleStart.ticks == 0xffffffff && restored.departure.ticks == 0xffffffff);
    state.actor = 4;
    restored.Reset(1);
    assert(restored.taskType == 1);
}

static void childSkills(GameClock& clock) {
    ChildStats child;
    const u32 abilities[] = {80, 80, 300, 600, 600, 600};
    const u32 interests[] = {120, 120, 240, 320, 320, 320};
    for (u32 chapter = 0; chapter < 6; ++chapter) {
        clock.Set(chapter, 0, 0, 0, 0, 0, 0);
        for (s32 i = 0; i < 6; ++i) {
            assert(GetChildAbilityLimit(&child, i) == abilities[chapter]);
            assert(GetChildSkillInterestLimit(&child, i) == interests[chapter]);
            u32 ability = abilities[chapter] * 7 / 10;
            u32 interest = interests[chapter] * 7 / 10;
            SetChildSkillAbility(&child, i, ability - 1);
            SetChildSkillInterest(&child, i, interest - 1);
            assert(!IsChildSkillAbilityHigh(&child, i) && !IsChildSkillInterestHigh(&child, i));
            SetChildSkillAbility(&child, i, ability);
            SetChildSkillInterest(&child, i, interest);
            assert(IsChildSkillAbilityHigh(&child, i) && IsChildSkillInterestHigh(&child, i));
        }
    }

    // Seasonal questions order skills differently from the memory card.
    const u32 order[] = {2, 3, 4, 0, 1, 5};
    for (s32 i = 0; i < 6; ++i) {
        SetChildSkillAbility(&child, i, 100 + i);
        SetChildSkillInterest(&child, i, 200 + i);
    }
    for (s32 i = 0; i < 6; ++i) {
        assert((child.*childAbilityReaders[i])() == 100 + order[i]);
        assert((child.*childInterestReaders[i])() == 200 + order[i]);
    }

    state.actor = 2;
    SetDailyChildInteractionCount(&child, 9);
    SetChildAbilityPoints(&child, 0, 40000);
    SetChildInterestPoints(&child, 0, 40001);
    SetChildSkillAbility(&child, 1, 1001);
    SetChildSkillInterest(&child, 1, 1001);
    SetChildAbilityPoints(&child, 1, 100000);
    SetChildInterestPoints(&child, 1, 100000);
    assert(GetChildAbilityPoints(&child, 1) == 99999 && GetChildInterestPoints(&child, 1) == 99999);
    UpdateDailyChildSkills(&child);
    assert(child.dailyChildInteractionCount == 0);
    assert(child.RanchingAbility() == 100 && GetChildAbilityPoints(&child, 0) == 40000);
    assert(child.RanchingInterest() == 201 && GetChildInterestPoints(&child, 0) == 1);
    assert(child.FarmingAbility() == 1000 && child.FarmingInterest() == 1000);
    assert(GetChildAbilityPoints(&child, 1) == 59999 && GetChildInterestPoints(&child, 1) == 59999);
}

static void childSave() {
    ChildStats child;
    assert(child.first == 50 && child.second == 50 && child.third == 50);
    child.entries[5].interestPoints = 1234;
    assert(SetDailyChildInteractionCount(&child, 10) == 9);
    child.flags.storage[1] = 0x80;
    PackedSaveBuffer<103> stream;
    child.Transfer(&stream);
    assert(stream.cursor == sizeof(stream.bytes) && stream.calls == 7);
    assert(stream.bytes[99] == 9 && stream.bytes[102] == 0x80);
    ChildStats restored;
    stream.Rewind();
    restored.Transfer(&stream);
    assert(restored.entries[5].interestPoints == 1234);
    assert(restored.dailyChildInteractionCount == 9 && restored.flags.Get(15));
}

int main() {
    maps();
    history();
    GameClock clock;
    selection(clock);
    queries(clock);
    dailyRecords(clock);
    residentSave();
    childSkills(clock);
    childSave();
}
