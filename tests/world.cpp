#include <cassert>
#include <cmath>

#include "game/MapContacts.h"
#include "game/MapResources.h"
#include "game/MapWorld.h"

#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(MapContact) == 0x28 && sizeof(MapContacts) == 4, "Contact layout");
static_assert(sizeof(CollisionLayer) == 4 && sizeof(MapCollisionSlot) == 0x10, "Map layer layout");
static_assert(sizeof(MapWorld) == 1, "Empty map controller");
#endif

static s32 currentRoom[27];
static u8 state[0x400];
void* gSceneController = currentRoom;
void* gRuntimeState = state;

extern "C" void OSReport(const char*, ...) {
    assert(false && "Unexpected map intersection failure");
}

static void contacts() {
    MapContact first, next;
    const Vec from = {1, 33, 1};
    ContactTarget target = {{4, 0, 1}, 0, {}};
    assert(gMapContacts && !first.Attached());
    assert(!first.Check(5, &from, 1, &target));
    target.position.x = 3.99f;
    assert(first.Check(5, &from, 2, &target));
    assert(first.Attached() && first.room == 5 && first.id == 2);
    assert(first.position.x == target.position.x);
    target.position.y = 7;
    assert(next.Check(5, &from, 3, &target) && !next.Attached());
    assert(next.Check(6, &from, 3, &target) && next.Attached());
    next.Remove();
    assert(first.Attached() && !next.Attached());
    target.otherRoom = 5;
    target.otherPosition = target.position;
    target.position.x = 2;
    assert(next.Check(6, &from, 4, &target) && !next.Attached());
    first.Remove();
    assert(next.Check(6, &from, 4, &target) && next.Attached());
    gMapContacts->Clear();
    assert(!next.Attached() && !next.prev && !next.next && !next.owner);
}

static void areas(MapWorld& world) {
    Vec point = {178, 1, 141};
    assert(world.InFarm(1, &point) && world.InNorthArea(1, &point));
    assert(!world.InNorthArea(7, &point));
    point = {157, 0, 158.8f};
    assert(world.InFarm(1, &point) && world.FarmSide(1, &point) == 2);
    point.z += 0.01f;
    assert(!world.InFarm(1, &point) && world.FarmSide(1, &point) == 0);
    point.x -= 0.01f;
    assert(world.FarmSide(1, &point) == 1);
    point = {135, 0, 109};
    assert(world.InWestArea(1, &point) && !world.InWestArea(2, &point));
    const Vec regions[3][2] = {
        {{171, 0, 111}, {180, 0, 118}},
        {{192, 0, 111}, {199, 0, 120}},
        {{216, 0, 112}, {229, 0, 130}},
    };
    for (s32 i = 0; i < 3; ++i) {
        for (const Vec& corner : regions[i]) {
            assert(world.CameraRegion(1, &corner) == i && world.CameraRegion(9, &corner) == -1);
        }
        Vec outside = regions[i][1];
        outside.x += 0.001f;
        assert(world.CameraRegion(1, &outside) == -1);
    }
    const Vec centers[] = {
        {163, 0, 135}, {178, 0, 130}, {194, 0, 134}, {175, 0, 116},
        {196, 0, 115}, {222, 0, 120}, {180, 0, 148}, {165, 0, 115},
    };
    for (u32 i = 0; i < 8; ++i) {
        assert(world.InArea(1, &centers[i], 1U << i));
        assert(!world.InArea(1, &centers[i], 0xFF ^ (1U << i)));
        assert(!world.OutsideAreas(1, &centers[i]) && world.OutsideAreas(9, &centers[i]));
    }
}

void testWorld(MapWorld& world) {
    contacts();
    areas(world);
    Vec point = {4, 5, 6}, result;
    assert(world.GroundHeight(&point) == 0 && !world.OnGround(&point));
    assert(world.GroundFlags(&point) == 0 && !world.CanFish(&point));
    assert(world.FishingArea(&point) == 5 && world.WaterHeight(&point) == 0);
    world.ClampFishingPoint(&result, &point);
    assert(result.x == 4 && result.y == 5 && result.z == 6);
    assert(!world.MoveInField(&result, &point, &point, 0, 0, 0));
    currentRoom[26] = 15;
    world.SetGround(3);
    assert(world.GroundForRoom(15) == 3 && world.GroundForRoom(1) == 10);
    assert(world.GroundForRoom(7) == 11 && world.GroundForRoom(9) == 12);
    assert(world.GroundForRoom(2) == 18 && world.RoomHeight(2, &point) == 0);
    world.Reset();
    assert(world.GroundForRoom(15) == 0);
    currentRoom[26] = 1;
}

static void near(f32 actual, f32 expected) {
    assert(std::fabs(actual - expected) < 0.001f);
}

void testField(MapWorld& world) {
    // Expected heights use barycentric interpolation on the raw disc triangles.
    Vec point = {72.37f, 0, 43.375f};
    assert(world.GroundForRoom(1) == 10 && world.OnGround(&point));
    assert(world.GroundFlags(&point) == 0x2020);
    near(world.GroundHeight(&point), 2.34896f);
    near(world.RoomHeight(1, &point), 2.34896f);
    Vec resolved;
    assert(!world.Resolve(&resolved, 1, &point, &point, nullptr, 4, 0, 0x80));
    near(resolved.y, 2.34896f);
    assert(!world.Resolve(&resolved, 1, &point, &point, nullptr, 4, 0, 0x800));
    near(resolved.y, point.y);
    point = {70.552f, 0, 12.474f};
    near(world.CameraHeight(&point), 20.01559f);
    point = {77.542f, 0, 105.458f};
    assert(world.InFieldObstacles(1, &point) && !world.InObjectArea(1, &point));
    assert(!world.InFieldObstacles(7, &point));
    const Vec water[] = {
        {235.667f, 17.28646f, 188.625f}, {183.667f, 13.38022f, 186.224f},
        {77.74f, 0.10419f, 105.656f}, {272.005f, 20.04685f, 133.677f},
    };
    for (s32 i = 0; i < 4; ++i) {
        point = water[i];
        point.y = -50;
        Vec result;
        assert(world.CanFish(&point) && world.FishingArea(&point) == i);
        near(world.WaterHeight(&point), water[i].y);
        world.ClampFishingPoint(&result, &point);
        near(result.x, point.x);
        near(result.z, point.z);
        near(result.y, water[i].y);
    }
}
