#include <cassert>
#include <cstddef>
#include <set>
#include <new>
#include "game/PackedArray.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Location.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"

static_assert(sizeof(RoomPlacement) == 44, "placement stride");
static_assert(sizeof(MapChangeRecord) == 60, "map transition stride");
static_assert(sizeof(ResidentSave) == 0x124, "resident save stride");
static_assert(offsetof(Resident, location) == 0x150, "resident location");

GameClock* gClock;
static RoomActors actors;
RoomActors* roomActors = &actors;
// Keep the packed array at offset 0x120A4 aligned for a host vtable pointer.
alignas(PackedArray) static u8 savedBuffer[0x2A400 + 4];
static u8* const saved = savedBuffer + 4;
void* gSaveGame = saved;
void* gMapWorldAlias;
static s32 activity;
static s32 action;
static s32 activeTest;
static s32 variant;

extern "C" {
bool CheckResidentActivityCondition(s32 condition, s32, s32 value, s32) {
    variant = value;
    return condition == activeTest;
}
s32 GetResidentModelVariant(Resident*) { return 0; }
const s8* GetResidentSave(Resident* actor) {
    return reinterpret_cast<const s8*>(SavedResident(saved, actor->id));
}
const s32* GetResidentMainAction(Resident*) { return &action; }
const s32* GetResidentActivity(Resident*) { return &activity; }
const s32* GetResidentMainActionType(Resident*) { return &action; }
}

static void placements() {
    std::set<const RoomPlacement*> lists;
    int references = 0;
    int records = 0;
    for (const RoomPlacement* list : roomPlacements) {
        if (!list) {
            continue;
        }
        ++references;
        if (lists.insert(list).second) {
            for (const RoomPlacement* p = list; ; ++p) {
                ++records;
                if (p->kind == -1) {
                    break;
                }
                assert(p->kind >= 0 && records <= 280);
            }
        }
    }
    assert(references == 72 && lists.size() == 43 && records == 280);
    assert(roomPlacements[48] == roomPlacements[4]);
    assert(roomPlacements[3][0].direction.z == 1.0f);
}

static void households() {
    for (int room = 0; room < 45; ++room) {
        RoomInfo info(room);
        RoomGroup group(static_cast<RoomId>(room));
        assert(info.Group() == group.id);
        assert(info.IsInterior() == (room >= 3));
        assert(group.Contains(room) == (room >= 3));
    }
    int count = 0;
    for (int id = 0; id < 26; ++id) {
        RoomGroup group(id);
        for (u32 i = 0; i < group.RoomCount(); ++i) {
            assert(group.Room(i) == 3 + count++);
        }
        assert(group.Room(group.RoomCount()) == 0);
        assert(group.Member(4) == -1 && !group.HasMember(-1));
    }
    assert(count == 42);
    Vec farm = RoomGroup(1).Position();
    assert(farm.x == 169.5f && farm.y == 0 && farm.z == 120.1875f);
    assert(RoomGroup(1).Direction().z == 1 && RoomGroup(22).Direction().z == -1);

    for (int spouse = 2; spouse <= 4; ++spouse) {
        Field<s32>(saved, 0x27E54) = spouse;
        int home = spouse == 2 ? 25 : spouse == 3 ? 13 : 14;
        for (u32 chapter = 0; chapter < 6; ++chapter) {
            gClock->Set(chapter, 0, 0, 0, 0, 0, 0);
            RoomGroup family(1);
            assert(family.Count() == (chapter ? 3u : 1u));
            assert(family.HasMember(spouse) == (chapter != 0));
            assert(RoomGroup(home).HasMember(spouse) == (chapter == 0));
            assert(MapChangePoint(11).Room() == (chapter ? 38 : 37));
        }
    }
    gClock->ticks = 0;
}

static void residents() {
    for (s32 slot = 1; slot <= 33; ++slot) {
        s32 id = RoomActors::ActorId(slot);
        assert(id == (slot <= 31 ? slot : slot + 3));
        assert(RoomActors::Slot(id) == slot);
        assert(static_cast<void*>(SavedResident(saved, id)) == saved + 0x124C4 + (slot - 1) * 0x124);
    }
    assert(RoomActors::ActorId(0) == -1 && RoomActors::ActorId(34) == -1);
    assert(!SavedResident(saved, 0) && !SavedResident(saved, 32));
    Resident resident = {};
    resident.id = 1;
    resident.variant = 12;
    actors.residents[1] = &resident;
    activeTest = 4;
    assert(actors.FirstCondition() == 4 && variant == 12);
    activeTest = 15;
    resident.mode = 3;
    assert(actors.Blocked(1) && variant == -1);
    resident.mode = 2;
    assert(actors.Blocked(1) && variant == 12);
    actors.residents[1] = NULL;
    assert(!actors.Blocked(1));
}

static void locations() {
    Vec point = {178, 0, 128};
    assert(MapForRoom(1, &point) == 2 && MapForRoom(2, &point) == 1);
    point.x = 207;
    point.z = 150.5f;
    assert(MapForRoom(1, &point) == 2);
    point.z = 150.51f;
    assert(MapForRoom(1, &point) == 1);

    const u32 house[] = {3, 44, 45, 46, 46, 46};
    const u32 chapterMaps[] = {39, 51, 52, 53, 54, 55};
    for (u32 chapter = 0; chapter < 6; ++chapter) {
        gClock->Set(chapter, 0, 0, 0, 0, 0, 0);
        assert(LocationAvailable(20) == (chapter == 0));
        assert(LocationAvailable(43) == (chapter >= 1));
        assert(LocationAvailable(98) == (chapter >= 2));
        assert(LocationAvailable(60) == (chapter >= 3));
        assert(MapForLocation(38) == house[chapter]);
        assert(MapForLocation(162) == chapterMaps[chapter]);
        const u32 secondRoom[] = {0, 4, 4, 46, 46, 46};
        assert(MapForLocation(62) == secondRoom[chapter]);
        assert(MapForRoom(4, &point) == (chapter >= 3 ? 47 : 4));
        for (s32 room = 3; room < 45; ++room) {
            assert(RoomForMap(MapForRoom(room, &point)) == room);
        }
    }
    assert(!LocationAvailable(37) && MapForLocation(39) == 49);
    Field<bool>(saved, 0x299AE) = true;
    assert(LocationAvailable(37) && MapForLocation(39) == 13);
    assert(MapForRoom(13, &point) == 49);
    Field<bool>(saved, 0x299AE) = false;
    gClock->ticks = 0;
}

static void doors() {
    int disabled = 0;
    int asymmetric = 0;
    for (int index = 0; index < 107; ++index) {
        MapChangePoint point(index);
        assert(point.ObjectId() == 82 + index);
        assert(point.record == &mapChangeRecords[index]);
        if (point.Room() == -1) {
            ++disabled;
            assert(!point.MayEnter(0) && !point.Available(0));
        } else {
            int link = point.record->link;
            assert(link >= 0 && link < 107);
            if (mapChangeRecords[link].link != index) {
                assert(index == 60 || index == 75 || index == 78);
                ++asymmetric;
            }
        }
        s32 text = -1;
        s32 speaker = -2;
        bool entered = point.Check(0, &text, &speaker);
        assert(point.Check(0, NULL, NULL) == entered);
        if (entered) {
            assert(text == -1 && speaker == -2);
        } else {
            assert(text > 0);
        }
        if (index == 67 || index == 68) {
            assert(text == index + 115 && speaker == 9);
        }
    }
    assert(disabled == 10 && asymmetric == 3);
    s32 text;
    s32 speaker;
    Field<s32>(saved, 0x11CC8) = 2;
    assert(!MapChangePoint(13).Check(-1, &text, &speaker));
    assert(text == 188 && speaker == 1);
    Field<s32>(saved, 0x11CC8) = 0;

    MapChangePoint door(8);
    assert(!door.Check(0, &text, &speaker) && text == 170 && speaker == -1);
    assert(door.Check(20, NULL, NULL));
    Resident resident = {};
    actors.residents[20] = &resident;
    resident.id = 20;
    resident.room = 17;
    activity = 1;
    assert(!door.Check(0, &text, NULL) && text == 168);
    activity = 2;
    assert(door.Check(0, NULL, NULL));
    action = 14;
    assert(!actors.InRoom(20, 17) && !actors.InGroup(20, 12));
    resident.location = 51;
    assert(actors.InGroup(20, 12));
    activity = 6;
    assert(!actors.InRoom(20, 17));
    SavedResident(saved, 20)->location = 51;
    assert(actors.InRoom(20, 17) && actors.InGroup(20, 12));
    assert(!actors.InGroup(20, 13));
    actors.residents[20] = NULL;

    gClock->Set(1, 0, 0, 0, 0, 0, 0);
    u8 storage[48] = {};
    PackedArray* flags = new (saved + 0x120A4) PackedArray(1, sizeof(storage), storage, 0);
    assert(MapChangePoint(101).MayEnter(0));
    {
        PackedValue flag = (*flags)[0x170];
        flag.value = 1;
    }
    assert(!MapChangePoint(101).MayEnter(0));
    flags->Clear();
    assert(MapChangePoint(101).MayEnter(0));
    flags->~PackedArray();
}

void testStorage();
void testMap();

int main() {
    GameClock clock;
    placements();
    households();
    residents();
    locations();
    doors();
    actors = RoomActors();
    activity = 1;
    testStorage();
    testMap();
}
