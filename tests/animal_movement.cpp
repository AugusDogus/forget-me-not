#include <cassert>
#include <cmath>
#include <cstring>

#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/List.inl"
#include "game/Location.h"
#include "game/MapObject.inl"
#include "game/MapWorld.h"
#include "save_stream.h"

static AnimalMotion::Save save;
static AnimalMotion::Companion companion;
static unsigned companions;

extern "C" {
AnimalMotion::Save* gSaveGame = &save;

AnimalMotion::Companion* GetSheepOrGoatRecordByIndex(void* list, s32 kind, u32 index) {
    assert(list == save.animals && kind == 24 && index <= companions);
    return index < companions ? &companion : nullptr;
}
}

// A small test map with two farm zones, a camera boundary and a wall at z = 0.
MapWorld* gMapWorld;

MapWorld::MapWorld() : Singleton<MapWorld, &gMapWorld>(this) {}
void MapWorld::Attach(MapObject*) {}
void MapWorld::Detach(MapObject* object) { object->MapObjectLink::Detach(); }
f32 MapWorld::RoomHeight(s32 room, Vec*) { return room + 0.5f; }
f32 MapWorld::GroundHeight(Vec*) { return 8; }
s32 MapWorld::CameraRegion(s32, const Vec* p) { return p->x >= 200 ? 1 : -1; }

bool MapWorld::InFarm(s32 room, const Vec* p) {
    return room == 1 && p->x >= 150 && p->x < 200 && p->z >= 0;
}

bool InMap2(void* world, s32 room, const Vec* p) {
    assert(world == gMapWorld && room == 1);
    return p->x >= 180;
}

u32 MapWorld::Resolve(Vec* out, s32 room, const Vec* from, const Vec* to, MapObjectBase* object,
                      u32 mode, f32 radius, u32 mask) {
    assert(room == 1 && mode == 4 && std::abs(radius - 0.3f) < 1e-6f && mask == object->Mask());
    *out = to->z < 0 ? *from : *to;
    return to->z < 0 ? ObjectContact : 0;
}

static void expect(const Vec& value, const Vec& expected) {
    assert(PSVECDistance(&value, &expected) < 1e-5f);
}

static void targets() {
    AnimalMovement m;
    assert(m.arrived && m.Mode() == 24 && m.stall == -1 && !m.object);
    assert(std::abs(m.speed - 0.1f) < 1e-6f && GetAnimalTargetDistanceSquared(&m) == 0);
    assert(!AdvanceAnimalMovement(&m, true));
    Vec point = {0.5f, 3, 4};
    SetAnimalPointTarget(&m, &point, 1, &origin);
    assert(m.Mode() == 11 && !m.arrived && GetAnimalTargetDistanceSquared(&m) == 25.25f);
    m.arrived = true;
    SetAnimalTargetOnModeChange(&m, 11, &origin, 7, &point, 3);
    assert(m.arrived && m.room == 1 && m.stall == -1);
    expect(m.target.position, point);
    SetAnimalTargetOnModeChange(&m, 12, &origin, 7, &point, 3);
    assert(!m.arrived && m.Mode() == 12 && m.stall == 3 && m.room == 7);
    expect(m.position, point);
    expect(m.target.position, origin);
    SetAnimalGroupTarget(&m, &point, 2, &unitZ);
    assert(m.Mode() == 22 && m.room == 2);
    SetAnimalFollowTarget(&m, 19, 64, 7, &origin);
    assert(m.targetId == 64 && m.Mode() == 19);
    ResetAnimalMovement(&m);
    assert(m.Mode() == 24 && m.arrived && m.targetId == -1 && m.stall == 0);
}

static void presets() {
    AnimalMovement m;
    const Vec shared = {193.1f, 0, 135.5f};
    SetAnimalPresetDestination(&m, 16, 1, &origin, -1);
    expect(m.target.position, shared);
    for (int i = 0; i < 8; ++i) {
        SetAnimalPresetDestination(&m, 9, 1, &origin, i);
        Vec outside = m.target.position;
        SetAnimalPresetDestination(&m, 10, 1, &origin, i);
        Vec inside = m.target.position;
        if (i == 0) expect(inside, shared);
        assert(m.stall == i && !m.arrived && PSVECDistance(&inside, &outside) > 0.5f);
        SetAnimalPresetDestination(&m, 10, 7, &unitZ, i + 1);
        assert(m.stall == i && m.room == 1);
        expect(m.target.position, inside);
        SetAnimalPresetDestination(&m, 9, 1, &origin, i + 8);
        expect(m.target.position, outside);
        SetAnimalPresetDestination(&m, 10, 1, &origin, i - 8);
        expect(m.target.position, inside);
    }
    for (int i = 0; i < 64; ++i) {
        ResetAnimalMovement(&m);
        SetAnimalPresetDestination(&m, 8, 1, &origin, 0);
        const Vec& p = m.target.position;
        assert(p.x >= 179 && p.x <= 179.9f && p.y == 0 && p.z >= 147.6f && p.z <= 148.4f);
    }
}

static void wandering() {
    AnimalMovement m;
    ConfigureAnimalWandering(&m, 10, 30, 20, 40, 35, 40);
    assert(m.weights[0] == 10 && m.weights[1] == 40 && m.weights[2] == 60 && m.weights[3] == 100);
    assert(m.minDistance == 250 && m.maxDistance == 250);
    for (int turn = 0; turn < 4; ++turn) {
        ConfigureAnimalWandering(&m, turn == 0 ? 100 : 0, turn == 1 ? 100 : 0,
                                 turn == 2 ? 100 : 0, turn == 3 ? 100 : 0, 2.5f, 12.5f);
        assert(m.minDistance == 25 && m.maxDistance == 125);
        for (int i = 0; i < 64; ++i) {
            ChooseAnimalWanderTarget(&m, 7, &axisEast, &unitZ);
            assert(m.Mode() == 20 && m.room == 7 && !m.arrived);
            Vec offset;
            PSVECSubtract(&m.target.position, &axisEast, &offset);
            f32 length = PSVECMag(&offset);
            assert(length > 2.4999f && length < 12.5001f && offset.y == 0);
            f32 angle = std::atan2(std::abs(offset.x), offset.z) * 180.0f / 3.14159265f;
            assert(std::abs(angle - turn * 60.0f) <= 30.001f);
        }
    }
    const Vec west = {155, 0, 5}, east = {185, 0, 5}, outside = {148, 0, 5};
    ChooseAlternateAnimalWanderTarget(&m, 1, &west, &unitZ);
    assert(m.Mode() == 21);
    assert(CheckAnimalWanderBounds(&m, &west, &west));
    assert(CheckAnimalWanderBounds(&m, &east, &east));
    assert(!CheckAnimalWanderBounds(&m, &west, &east));
    assert(!CheckAnimalWanderBounds(&m, &east, &west));
    assert(!CheckAnimalWanderBounds(&m, &west, &outside));
    m.target.position = east;
    assert(!AdvanceAnimalMovement(&m, true) && m.arrived);
    expect(m.position, west);
    m.position = outside;
    assert(CheckAnimalWanderBounds(&m, &m.position, &east));
    assert(m.Mode() == 20 && !m.arrived);
    expect(m.target.position, {162.3f, 1.5f, 154.1f});
    m.position = {205, 0, 10};
    assert(CheckAnimalWanderBounds(&m, &m.position, &west));
    expect(m.target.position, {193.5f, 1.5f, 157});
}

static void steps(MapObject& object) {
    AnimalMovement m;
    const Vec point = {3, 77, 4};
    SetAnimalPointTarget(&m, &point, 7, &origin);
    m.speed = 2.5f;
    // Without an object the room supplies height and the function returns false even on a step.
    assert(!AdvanceAnimalMovement(&m, true) && !m.arrived);
    expect(m.position, {1.5f, 7.5f, 2});
    expect(m.direction, {0.6f, 0, 0.8f});
    assert(!AdvanceAnimalMovement(&m, true) && m.arrived);
    expect(m.position, {3, 7.5f, 4});

    SetAnimalMovementObject(&m, &object);
    ConfigureAnimalWandering(&m, 25, 25, 25, 25, 1, 2);
    SetAnimalTargetOnModeChange(&m, 6, &point, 1, &origin, 0);
    assert(AdvanceAnimalMovement(&m, true));
    expect(m.position, {1.5f, 8, 2});
    AnimalMovement previous = m;
    SetAnimalPointTarget(&m, &point, 1, &origin);
    assert(TryAnimalMovementPlan(&m, &previous));
    assert(!m.arrived && m.Mode() == 11);
    expect(m.position, origin);
    assert(AdvanceAnimalMovement(&m, true));
    expect(m.position, {1.5f, 0, 2});
    SetAnimalPointTarget(&m, &axisNorth, 1, &origin);
    assert(!TryAnimalMovementPlan(&m, &previous));
    assert(m.Mode() == 6 && object.Contact() == MapWorld::ObjectContact);
    expect(m.position, previous.position);
    SetAnimalPointTarget(&m, &axisNorth, 1, &origin);
    assert(!AdvanceAnimalMovement(&m, true));
    assert(m.Mode() == 11 && !m.arrived);
    expect(m.target.position, {162.3f, 1.5f, 154.1f});

    const Vec inside = {199, 0, 5}, beyond = {205, 0, 5};
    SetAnimalPointTarget(&m, &beyond, 1, &inside);
    assert(!AdvanceAnimalMovement(&m, true) && !m.arrived);
    expect(m.position, inside);
    SetAnimalTargetOnModeChange(&m, 20, &beyond, 1, &inside, 0);
    assert(IsAnimalStepBlockedByCameraRegion(&m, &beyond) && m.arrived);
    SetAnimalTargetOnModeChange(&m, 21, &inside, 1, &beyond, 0);
    assert(!IsAnimalStepBlockedByCameraRegion(&m, &beyond) && !m.arrived);
}

static void follow() {
    AnimalMovement m;
    m.speed = 1;
    for (int mode = 18; mode <= 19; ++mode) {
        SetAnimalFollowTarget(&m, mode, 64, 1, &origin);
        save.positions[64] = {3, 10, 0};
        assert(!AdvanceAnimalMovement(&m, false) && !m.arrived);
        expect(m.target.position, save.positions[64]);
        expect(m.position, {1, 1.5f, 0});
        assert(!AdvanceAnimalMovement(&m, false) && m.arrived);
        expect(m.position, {1, 1.5f, 0});
        SetAnimalFollowTarget(&m, mode, 64, 1, &origin);
        save.positions[64] = {5, 0, 0};
        assert(!AdvanceAnimalMovement(&m, false) && m.arrived);
        expect(m.position, {0, 1.5f, 0});
    }
    companion.id = 3;
    companion.priority = 8;
    save.positions[3] = {0, 0, 1};
    for (companions = 0; companions <= 1; ++companions) {
        ChooseAnimalChaseTarget(&m, 64, 7, &origin, 4);
        assert(m.Mode() == 22 && m.room == 7 && !m.arrived);
        assert(std::abs(PSVECMag(&m.direction) - 1) < 1e-5f);
        f32 length = PSVECMag(&m.target.position);
        assert(length > 0.999f && length < 3.001f && std::abs(length - std::round(length)) < 1e-5f);
    }
}

static void saveMovement(MapObject& object) {
    AnimalMovement m;
    const Vec point = {1, 2, 3};
    SetAnimalTargetOnModeChange(&m, 13, &point, 7, &axisEast, -2);
    m.direction = axisNorth;
    m.targetId = 9;
    m.speed = 0.25f;
    ConfigureAnimalWandering(&m, 5, 10, 15, 70, 2.5f, 3);
    SaveBuffer<60> stream;
    static_cast<SaveEntry&>(m).Serialize(&stream);
    assert(stream.cursor == 60 && stream.calls == 12);
    assert(std::memcmp(stream.bytes, &point, sizeof(point)) == 0);
    assert(std::memcmp(stream.bytes + 24, m.weights, 4) == 0);
    assert(stream.bytes[28] == 25 && stream.bytes[29] == 30 && stream.bytes[30] == 254);
    assert(std::memcmp(stream.bytes + 31, &axisEast, sizeof(Vec)) == 0);
    assert(std::memcmp(stream.bytes + 43, &axisNorth, sizeof(Vec)) == 0);
    AnimalMovement loaded;
    SetAnimalMovementObject(&loaded, &object);
    stream.Rewind();
    static_cast<SaveEntry&>(loaded).Serialize(&stream);
    assert(stream.cursor == 60 && stream.calls == 12);
    assert(loaded.object == &object && loaded.Mode() == 13 && loaded.targetId == 9);
    assert(loaded.room == 7 && !loaded.arrived && loaded.speed == 0.25f && loaded.stall == -2);
    assert(std::memcmp(loaded.weights, m.weights, 4) == 0);
    assert(loaded.minDistance == 25 && loaded.maxDistance == 30);
    expect(loaded.position, axisEast);
    expect(loaded.direction, axisNorth);
    expect(loaded.target.position, point);
}

int main() {
    MapWorld world;
    MapObject object;
    object.kind = 1;
    object.ConfigureDefault();
    targets();
    presets();
    wandering();
    steps(object);
    follow();
    saveMovement(object);
}
