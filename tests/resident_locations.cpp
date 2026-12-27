#include <cassert>
#include <cstddef>
#include <cstring>
#include "game/ResidentLocations.h"
#include "game/ResidentSchedules.h"
#include "game/ResidentTargetActions.h"
#include "game/RoomActors.h"
#include "game/Task.h"

using namespace ResidentLocationData;

static_assert(sizeof(Record) == 20 && offsetof(Record, type) == 18, "location stride");
static_assert(offsetof(Record, category) == 19, "location category");
static_assert(sizeof(Traits) == 8 && offsetof(Traits, scheduledDays) == 6, "trait stride");
static_assert(sizeof(ResidentSchedules::Visit) == 4, "visit stride");
static_assert(sizeof(ResidentTargetActions::Rule) == 12, "target action stride");

extern u32 scheduleIndoorBit, scheduleOutdoorBit, outdoorLocationBit;
extern u32 childAlternateBlockFlag;
extern u32 childStatFlag1, childStatFlag2, childStatFlag3;
extern u32 childStatFlag4, childStatFlag5, childStatFlag6;

static void locationFlags() {
    const u32 statFlags[] = {childStatFlag1, childStatFlag2, childStatFlag3,
                             childStatFlag4, childStatFlag5, childStatFlag6};
    for (u32 i = 0; i < 6; ++i) {
        assert(statFlags[i] == 116u + childStatOrder[i]);
    }
    assert(childAlternateBlockFlag == 115);
    assert(scheduleIndoorBit == 0 && scheduleOutdoorBit == 1);
    assert(outdoorLocationBit == scheduleOutdoorBit);
    BitMask<16> flags;
    u32 statCounts[6] = {};
    for (u32 id = 0; id < 194; ++id) {
        const Record& record = residentLocations[id];
        u8 bytes[18];
        std::memcpy(bytes, &record, sizeof(bytes));
        flags.Load(sizeof(bytes), bytes);
        if (record.type == Indoor) {
            assert(flags.Get(scheduleIndoorBit) && !flags.Get(scheduleOutdoorBit));
        } else if (record.type == Outdoor) {
            assert(!flags.Get(scheduleIndoorBit) && flags.Get(scheduleOutdoorBit));
        } else if (record.type == ResidentTarget) {
            assert(id >= 2 && id <= 35 && flags.Get(id));
        }
        if (id == 38) {
            // This home is indoors but falls outside the type 4 candidate pass.
            assert(record.type == Other && record.category == 3 && flags.Get(scheduleIndoorBit));
        }
        for (u32 i = 0; i < 6; ++i) {
            statCounts[i] += flags.Get(statFlags[i]);
        }
    }
    const u32 expected[] = {6, 8, 3, 5, 2, 5};
    for (u32 i = 0; i < 6; ++i) {
        assert(statCounts[i] == expected[i]);
    }
}

static void residentSlots() {
    for (const TraitSlot& pair : residentTraitSlots) {
        assert(RoomActors::Slot(pair.actor) == pair.slot);
        assert(RoomActors::ActorId(pair.slot) == pair.actor);
        assert(residentSchedules[pair.slot].count > 0);
        const ResidentTargetActions::Actions& actions = residentTargetActions[pair.slot];
        assert(actions.ruleCount == 1 && actions.rules->chapters == 0x3F);
        assert(actions.rules->variant == (pair.slot == 26 ? -1 : 0));
        assert(actions.rules->group == -1);
        assert(actions.groupCount == 0 && !actions.groups && actions.setCount == 0 && !actions.sets);
    }
    assert(!residentTargetActions[0].rules);
    assert(residentSchedules[34].count == 11);
    assert(residentSchedules[35].count == 13);
    assert(residentSchedules[36].count == 10);
}

int main() {
    locationFlags();
    residentSlots();
}
