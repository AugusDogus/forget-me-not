#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#include "disc.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/MapCondition.h"
#include "game/MapContacts.h"
#include "game/MapObject.inl"
#include "game/MapWorld.h"
#include "game/MapResources.h"

#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(MapObject) == 0xB4 && sizeof(MapObjectBase) == 0x34, "Map object layout");
static_assert(sizeof(MapObjectList) == 0x2C && sizeof(MapObjectLink) == 0x14, "Link layout");
static_assert(sizeof(MapSoundArchive) == 0x40 && sizeof(MapEntryArchive) == 0x14, "Archive layout");
#endif

extern MapObject stalls[8], stallStates[2][8], extraObject;
extern FieldCollisionArchive fieldCollisionArchive;
extern s32 roomCollisionIds[82], roomEntries[82], roomListeners[53];
extern MapListeners listeners;

alignas(Barn) static u8 save[0x29A00];
void* gSaveGame = save;
GameClock* gClock;
void testWorld(MapWorld& world);
void testField(MapWorld& world);

extern "C" const s32* FindAnimalRecord(void*, s32) { assert(false); }

// Enable one room condition at a time, independently of save data.
static u32 activeCondition;
bool MapCondition(u32 id) {
    return id == activeCondition;
}

static void expect(const Vec& actual, const Vec& expected) {
    assert(std::fabs(actual.x - expected.x) < 0.0001f);
    assert(std::fabs(actual.y - expected.y) < 0.0001f);
    assert(std::fabs(actual.z - expected.z) < 0.0001f);
}

static int size(const MapObjectList& list) {
    int count = 0;
    const MapObjectLink* prev = &list.head;
    for (auto* link = list.head.next; link != &list.tail; link = link->next) {
        assert(link->owner == &list && link->prev == prev && link->value);
        prev = link;
        assert(++count < 100);
    }
    assert(list.tail.prev == prev);
    return count;
}

static void objects(MapWorld& world) {
    MapObject first, second;
    first.ConfigureById(47);
    assert(std::fabs(first.radius - 0.9f) < 0.00001f && first.mask == 0x16F && first.enabled);
    second.ConfigureBySlot(26);
    assert(second.index == 37 && second.archive == 0 && second.radius == 0.5f && second.mask == 0x36F);
    first.Attach();
    second.Attach();
    assert(size(mapObjects) == 2 && mapObjects.head.next->value == &first);
    first.Detach();
    assert(!first.owner && !first.prev && !first.next && size(mapObjects) == 1);
    first.Attach();
    world.ClearObjects();
    assert(!size(mapObjects) && !first.owner && !second.owner);

    first.position = {3, 5, -2};
    first.heading = {1, 0, 0};
    first.kind = 6;
    Mtx m, inv;
    first.Matrices(m, inv);
    Vec forward = {0, 0, 1}, moved;
    PSMTXMultVec(m, &forward, &moved);
    expect(moved, {4, 5, -2});
    PSMTXMultVec(inv, &moved, &moved);
    expect(moved, forward);
    assert(!first.CheckPosition() && first.Contact() == 0);
    first.Move(&moved, &origin, &forward);
    expect(moved, forward);
    assert(first.Contact() == 0);

    MapObject blocker;
    blocker.ConfigureDefault();
    blocker.position = first.position;
    blocker.kind = first.kind;
    blocker.Attach();
    assert(first.CheckPosition() && first.Contact() == MapWorld::ObjectContact);
    first.Move(&moved, &origin, &first.position);
    expect(moved, {3, 0, -0.79f});
    assert(first.Contact() == MapWorld::ObjectContact);
    blocker.enabled = false;
    assert(!first.CheckPosition() && first.Contact() == 0);
    blocker.Detach();

    MapObjectPose pose = {};
    pose.position = first.position;
    pose.heading = first.heading;
    pose.kind = 20;
    {
        LinkedMapObject linked;
        linked.pose = &pose;
        linked.Attach();
        assert(size(linkedMapObjects) == 1 && !size(mapObjects) && linked.Kind() == 20);
        Mtx linkedWorld, linkedInv;
        linked.Matrices(linkedWorld, linkedInv);
        assert(!std::memcmp(m, linkedWorld, sizeof(m)) && !std::memcmp(inv, linkedInv, sizeof(inv)));
    }
    assert(!size(linkedMapObjects));
    second.Place(13);
    second.Matrices(m, inv);
    PSMTXMultVec(m, &forward, &moved);
    expect(moved, forward);
    second.Unload();
}

static void resolveObjects(MapWorld& world) {
    MapObjectPose pose = {};
    pose.kind = 2;
    LinkedMapObject linked;
    linked.pose = &pose;
    linked.ConfigureDefault();
    linked.Attach();
    const Vec from = {-2, 6, 0}, to = {0, 8, 0};
    Vec result;
    assert(world.Resolve(&result, 2, &from, &to, nullptr, 4, 0.5f, 4) == MapWorld::LinkedContact);
    expect(result, {0, 0, 0.81f});
    assert(!world.Resolve(&result, 2, &from, &to, &linked, 4, 0.5f, 4));
    expect(result, origin);
    assert(!world.Resolve(&result, 2, &from, &to, nullptr, 4, 0.5f, 0x84));
    expect(result, origin);
    assert(!world.Resolve(&result, 3, &from, &to, nullptr, 4, 0.5f, 4));
    expect(result, origin);

    // Deflection changes the destination without reporting a blocking contact.
    assert(!world.Resolve(&result, 2, &from, &to, nullptr, 4, 0.5f, 0x14));
    expect(result, {0, 0, -0.04f});
    assert(!world.Resolve(&result, 2, &to, &to, nullptr, 2, 0.5f, 0x14));
    expect(result, origin);

    world.AppendExtra(&linked);
    assert(!size(linkedMapObjects));
    MapObject barrier;
    barrier.ConfigureDefault();
    barrier.kind = 2;
    barrier.position = {0, 0, 1.2f};
    barrier.Attach();
    // The extra object pushes the destination into the ordinary object's radius.
    result = to;
    assert(world.Resolve(&result, 2, &from, &result, nullptr, 4, 0.5f, 10) ==
           (MapWorld::ExtraContact | MapWorld::ObjectContact));
    expect(result, {0, 0, 0.39f});
    world.ClearExtra();
}

static void resolveRoom(MapWorld& world) {
    u16 face[] = {1, 0, 1, 2};
    f32 vertices[] = {0, 0, 0, 10, 0, 0, 0, 0, 10};
    FloatNode node = {{0, 0, 0}, {10, 0, 10}, {}, 1, 3, 0, face, vertices, nullptr};
    CollisionRecord record = {};
    const Vec from = {3, 5, 2}, to = {3, 1, 0.25f};
    record.Select(&from, &node, 1);
    record.SetSphere();
    auto& archive = roomCollisionArchive.collisions;
    archive.records = &record;
    archive.count = 1;
    assert(gMapResources->RoomCollision(40) == &record);

    // Condition IDs in increasing order of the room surface bit.
    const u32 conditions[] = {0xA1, 0x9E, 0xEC, 0x1F, 0x1A, 0x20, 0x18,
                              0x19, 0x1B, 0x17, 0x11, 0x8A, 0x8D, 0xEB};
    Vec result;
    for (u32 id : conditions) {
        activeCondition = id;
        for (u32 bit = 0; bit < 14; ++bit) {
            face[0] = 1 << bit;
            u32 hit = world.Resolve(&result, 40, &from, &to, nullptr, 2, 0, 1);
            assert(hit == (id == conditions[bit] ? 1u : 0u));
            expect(result, {3, 0, hit ? 2.0f : 0.25f});
        }
    }
    activeCondition = 0;
    face[0] = 0x8000;
    assert(!world.Resolve(&result, 40, &from, &to, nullptr, 2, 0, 1));
    assert(world.Resolve(&result, 40, &from, &to, nullptr, 2, 0, 0x201) == MapWorld::GroundContact);
    assert(world.Resolve(&result, 40, &from, &to, nullptr, 2, 0, 0x401) == MapWorld::GroundContact);
    // Movement may leave a blocked surface that a position check reports.
    assert(!world.Resolve(&result, 40, &from, &to, nullptr, 4, 0, 0x201));
    expect(result, {3, 0, 0.25f});

    // Moving a mesh into an extra object's radius rejects the whole move.
    MapObject mesh, extra;
    mesh.ConfigureDefault();
    mesh.Bind(0, 1);
    mesh.kind = extra.kind = 40;
    mesh.heading = {0, 0, 1};
    mesh.position = to;
    extra.ConfigureDefault();
    extra.position = {6, 0, 0};
    world.AppendExtra(&extra);
    assert(world.Resolve(&result, 40, &from, &to, &mesh, 4, 0, 8) == MapWorld::LinkedContact);
    expect(result, {3, 0, 2});
    world.ClearExtra();

    // The same mesh acts as a transformed wall when attached to the ordinary list.
    mesh.Attach();
    const Vec start = {6, 0, -1};
    assert(world.Resolve(&result, 40, &start, &extra.position, nullptr, 4, 0.3f, 2) ==
           MapWorld::ObjectContact);
    expect(result, {6, 0, -0.06f});
    mesh.Detach();
    archive.records = nullptr;
    archive.count = 0;
}

static s32 variant(s32 room, s32 chapter, int flags) {
    if (room == 3 && chapter) {
        return chapter == 1 ? 45 : chapter == 2 ? 46 : 47;
    }
    if ((room == 4 || room == 5) && chapter >= 3) {
        return room + 44;
    }
    if (room == 7 && (flags & 1)) return 50;
    if (room == 10 && (flags & 2)) return 51;
    if (room == 13 && (flags & 4)) return 52;
    if (room == 40 && chapter) return 76 + chapter;
    return room;
}

static void variants(MapResources& resources) {
    for (s32 chapter = 0; chapter < 6; ++chapter) {
        gClock->Set(chapter, 0, 0, 0, 0, 0, 0);
        for (s32 flags = 0; flags < 8; ++flags) {
            save[0x299A6] = flags & 1;
            save[0x299A5] = (flags >> 1) & 1;
            save[0x299AE] = (flags >> 2) & 1;
            for (s32 room = 0; room < 82; ++room) {
                s32 expected = variant(room, chapter, flags);
                assert(MapResources::RoomVariant(room) == expected);
                s32 id = roomCollisionIds[expected];
                assert(resources.RoomCollision(room) == (id == -1 ? nullptr : resources.Collision(id, 1)));
            }
        }
    }
}

static void loadDisc() {
    u32 pointer, count;
    assert(std::fread(&pointer, 4, 1, stdin) == 1 && pointer == sizeof(void*));
    assert(std::fread(&count, 4, 1, stdin) == 1 && count == 17);
    for (u32 i = 0; i < count; ++i) {
        char name[32];
        u32 length;
        assert(std::fread(name, sizeof(name), 1, stdin) == 1 && !name[31]);
        assert(std::fread(&length, 4, 1, stdin) == 1);
        std::vector<u8> data(length);
        assert(std::fread(data.data(), 1, length, stdin) == length);
        addFile(name, data.data(), length);
    }
}

static void triggers(MapResources& resources, MapWorld& world) {
    auto* entries = roomEntryArchive.entries;
    assert(entries && entries->Count() == 61 && entries->Relocate(entries) == entries);
    for (s32 room = 0; room < 82; ++room) {
        s32 index = roomEntries[room];
        assert(resources.RoomEntry(room) == (index < 0 ? nullptr : entries->At(index)));
    }
    auto* room = resources.RoomEntry(1);
    assert(room->count == 2 && room->Kind(0) == 0 && room->Kind(1) == 3);
    Vec inside = {150, 40, 264}, outside = {154, 0, 264};
    assert(world.SetTriggerPath(1, &inside, &outside) && world.Triggered(0));
    assert(world.SetTriggerPath(1, &outside, &inside) && !world.Triggered(0));
    Vec left = {250, 0, 165}, right = {251, 1, 165};
    assert(room->Crosses(1, &left, &right, 0) && room->Crosses(1, &right, &left, 0));
    assert(room->Crosses(1, &right, &left, 1) && !room->Crosses(1, &left, &right, 1));
    assert(world.SetTriggerPath(1, &left, &right) && world.Triggered(1));
    assert(world.SetTriggerPath(1, &right, &left) && !world.Triggered(1));
    assert(world.SetTriggerPath(0, &left, &right) && !world.Triggered(1));
}

static void rooms(MapResources& resources) {
    auto& root = listeners.tree->data->root;
    assert(root.Leaf() && root.count == 22);
    for (u32 room = 0; room < 53; ++room) {
        Vec expected = origin;
        for (u32 i = 0; i < root.count; ++i) {
            const ObjectPoint* point = root.Point(i);
            if (point->id == roomListeners[room]) {
                expected = {point->transform[0][3], point->transform[1][3], point->transform[2][3]};
            }
        }
        expect(resources.ListenerPosition(room), expected);
    }
    expect(resources.ListenerPosition(53), origin);
    auto* sounds = resources.Sounds();
    assert(sounds && sounds->idCount == 16 && sounds->count == 21);
    for (u32 id = 0; id < 16; ++id) {
        assert(sounds->firstRow[id] == static_cast<s32>(id < 3 ? id : id + 5));
    }
    assert(roomCollisionArchive.collisions.count == 54 && fieldCollisionArchive.collisions.count == 53);
    assert(resources.Collision(54, 1) == CollisionRecord::Fallback());
    for (s32 group = 0; group < 3; ++group) {
        u32 count = group == 0 ? 53 : group == 1 ? 54 : 21;
        for (u32 i = 0; i < count; ++i) {
            CollisionRecord* record = resources.Collision(i, group);
            assert(record->node && record->type < 2 && std::isfinite(record->radius));
        }
        assert(resources.Collision(count, group) == CollisionRecord::Fallback());
    }
}

int main(int argc, char** argv) {
    GameClock clock;
    MapWorld world;
    assert(gMapWorld == &world && gMapResources);
    MapResources& resources = *gMapResources;
    testWorld(world);
    Barn* barn = new (save + 0x123D0) Barn();
    for (int i = 0; i < 8; ++i) {
        barn->SetEnabled(i, i % 2);
        barn->stalls[i].mode = i / 4;
    }
    objects(world);
    resolveObjects(world);
    resolveRoom(world);
    resources.Reset();
    variants(resources);
    bool retail = argc == 2 && !std::strcmp(argv[1], "--disc");
    if (retail) {
        loadDisc();
    }
    for (s32 chapter = 0; chapter < 6; ++chapter) {
        clock.Set(chapter, 0, 0, 0, 0, 0, 0);
        save[0x299A4] = chapter % 2;
        world.LoadField();
        assert(size(mapObjects) == 25 && extraObject.kind == 13 && extraObject.index == 23);
        for (s32 i = 0; i < 8; ++i) {
            assert(stalls[i].enabled == barn->Enabled(i) && stalls[i].kind == 7);
            assert(stalls[i].index == 18 - i / 2 + 4 * (i % 2));
            for (s32 mode = 0; mode < 2; ++mode) {
                const MapObject& obj = stallStates[mode][i];
                assert(obj.index == stalls[i].index + 9 + 8 * mode);
                assert(obj.enabled == (barn->Mode(i) == mode));
            }
        }
        if (retail) {
            for (int kind : {1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13}) assert(world.Ready(kind));
            testField(world);
            rooms(resources);
            triggers(resources, world);
            if (chapter == 5) variants(resources);
        }
        world.Release();
        assert(!size(mapObjects));
        for (int i = 0; i < 15; ++i) {
            assert(!resources.Ready(i) && !resources.Resource(i)->file.buffer);
        }
        checkFileSystem();
    }
    delete gMapContacts;
    delete gMapResources;
    gMapResources = nullptr;
    if (retail) std::puts("Verified 17 map files and 3,936 room variants");
}
