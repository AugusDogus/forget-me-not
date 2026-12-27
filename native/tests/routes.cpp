#include "data/formats.h"
#include "disc.h"
#include "dolphin/arc.h"
#include "dolphin/mtx.h"
#include "game/FieldActor.h"
#include "game/Location.h"
#include "game/ResidentRoomChange.h"
#include "game/ResidentSlots.h"
#include "game/ResourceArchive.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"

#include <cstddef>
#include <cstring>
#include <iostream>

void InitializeGame();

struct ActionArgs {
    s32 type;
    RoomAction room;
    s32 unused;
};

extern "C" {
void AwlCreateRoomActors(const char*, int);
void AwlDestroyRoomActors();
void PlaceResidentAtLocation(Resident*, s32);
s32 ResolveEventActorId(s32);
s32 MapForChangePoint(u32);
ResidentAction* GetResidentMainAction(Resident*);
ResidentAction* ReplaceResidentAction(s32, void*, Resident*, const ActionArgs&);
bool HasResidentRouteSearchLock(Resident*);
void SetRouteSearchMap(RouteSearch*, const IdMapController*);
bool SetRouteSearchStart(RouteSearch*, u32);
bool SetRouteSearchGoal(RouteSearch*, u32);
s32 StepRouteSearch(RouteSearch*);
u32 CopyRoutePositions(RouteSearch*, Vec*, u32);
extern u32 lowArenaAllocationCount;
}

namespace {
using awl::be32;
using awl::Bytes;
using awl::data::Buffer;
using awl::data::convert;

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void verifyRoute(const IdMapController& map, u32 start, u32 goal) {
    RouteSearch search(&map);
    SetRouteSearchMap(&search, &map);
    check(SetRouteSearchStart(&search, start) && SetRouteSearchGoal(&search, goal),
          "Rejected a valid route endpoint");
    for (unsigned steps = 0; steps < 10000 && !search.result; ++steps) StepRouteSearch(&search);
    check(search.result == 1 && search.path.count &&
              search.path.At(0) == start && search.path.At(search.path.count - 1) == goal,
          "Route search failed to connect the requested endpoints");
    check(search.path.count <= map.Info()->nodeCount, "Returned route contains a cycle");
    for (u32 i = 1; i < search.path.count; ++i) {
        const auto* from = map.NodeAt(search.path.At(i - 1));
        bool linked = false;
        for (u32 j = 0; j < from->count; ++j) {
            if (search.Link(from->links, j).point == search.path.At(i)) linked = true;
        }
        check(linked, "Returned route contains a nonexistent connection");
    }
    Vec point{};
    check(CopyRoutePositions(&search, &point, 1) == 1 &&
              point.x == map.NodeAt(start)->x && point.z == map.NodeAt(start)->z && point.y == 0,
          "Copying a truncated route changed its starting position");
    check(!StepRouteSearch(&search) && !search.phase && !search.path.count && !search.path.first,
          "Stepping a finished route failed to reset its queues");
}

void verifyBlockBoundary() {
    // One more connected edge than fits in a block, plus an isolated destination.
    struct Chain {
        IdResource resource;
        PathNode points[67];
        RouteStep links[65];
    } chain{};
    chain.resource = {0xf0e1f4e8, 67, 65, 0, offsetof(Chain, points), offsetof(Chain, links),
                      sizeof(Chain)};
    for (u32 i = 0; i < 65; ++i) {
        chain.points[i] = {f32(i), 0, i, 1, u32(i * sizeof(RouteStep))};
        chain.links[i] = {u32((i + 1) * sizeof(PathNode)), 1};
    }
    IdMapController map{};
    map.resource = &chain.resource;
    verifyRoute(map, 0, 65 * sizeof(PathNode));
    RouteSearch search(&map);
    SetRouteSearchMap(&search, &map);
    check(!SetRouteSearchStart(&search, 1) && !SetRouteSearchGoal(&search, sizeof(chain.points)),
          "Accepted an unaligned or out-of-range route point");
    check(SetRouteSearchStart(&search, 0) && SetRouteSearchGoal(&search, 66 * sizeof(PathNode)),
          "Rejected a valid disconnected endpoint");
    for (unsigned step = 0; step < 200 && !search.result; ++step) StepRouteSearch(&search);
    check(search.result == 2 && !search.path.count && !search.visited.first &&
              !search.queues[0].first && !search.queues[1].first && !search.queues[2].first,
          "An unreachable goal retained an unfinished route or a search queue");
}

void verifyFacilities(SaveGame& save) {
    struct Facility {
        int location;
        bool SaveGame::*enabled;
    };
    const Facility facilities[] = {{37, &SaveGame::flag299AE}, {56, &SaveGame::facility2},
                                   {58, &SaveGame::facility1}, {77, &SaveGame::calfAreaActive},
                                   {132, &SaveGame::facility0}};
    for (auto [location, enabled] : facilities) {
        const bool initial = save.*enabled;
        for (bool available : {false, true}) {
            save.*enabled = available;
            check(LocationAvailable(location) == available, "Wrong facility availability");
            if (location == 37) {
                const Vec point{};
                const int expected = available ? 49 : 13;
                check(MapForRoom(13, &point) == expected && MapForChangePoint(4) == expected,
                      "Room and door selected different facility maps");
            }
        }
        save.*enabled = initial;
    }
}

void verifyDoorway(Resident& actor, SceneController& scene, const SaveGame& save) {
    // Room 9 has one exit. The linked world door is point 1.
    scene.currentMode = 9;
    const MapChangePoint point(44);
    Vec position = point.record->position;
    DoorActor door(point.ObjectId(), &position, &point.record->direction, point.index);
    auto routeToDoor = [&](int location) {
        const ActionArgs args{2, {0, -1, -1, location}, 0};
        ReplaceResidentAction(2, actor.mainStorage, &actor, args);
        for (int step = 0; step < 16; ++step) {
            auto* action = GetResidentMainAction(&actor);
            if (action->type == ResidentRoomChange::Exiting) return action;
            check(action->type == 2 || action->type == 3, "Resident abandoned the route to the door");
            action->Handle(0x600);
            action->Change(0x600);
        }
        throw std::runtime_error("Resident did not reach the door");
    };
    auto cross = [&](ResidentAction* action) {
        auto* transition = static_cast<ResidentRoomChange*>(action);
        check(action->Interrupt(0) && door.visitor == ResolveEventActorId(actor.id) &&
                  door.angle > 0 && !actor.flags.Get(2),
              "Visible door did not open for the resident");
        gClock->AddSeconds(89);
        action->Handle(0);
        check(transition->state == ResidentRoomChange::Waiting && !action->Change(0),
              "Resident crossed before the door opened");
        gClock->AddSeconds(1);
        action->Handle(0);
        check(transition->state == ResidentRoomChange::Walking, "Resident failed to start walking");
        for (int step = 0; step < 120 && transition->state == ResidentRoomChange::Walking; ++step)
            action->Handle(0);
        check(transition->state == ResidentRoomChange::Closing &&
                  actor.position.z == transition->points[1].z, "Resident stopped in the doorway");
        check(!action->Interrupt(0) && door.angle == 0 && door.visitor == -1 && action->Change(0),
              "Resident did not close and release the door");
    };

    auto* exit = routeToDoor(41);
    check(exit->Change(0), "Offscreen exit did not start room entry");
    auto* entry = GetResidentMainAction(&actor);
    check(entry->type == ResidentRoomChange::Entering && actor.room == 9 &&
              save.rooms[actor.id] == 9 && actor.flags.Get(2), "Resident did not enter room 9");
    cross(entry);
    check(GetResidentMainAction(&actor)->type == 2 && !actor.flags.Get(2) &&
              actor.position.x == 0.046875f && actor.position.z == -0.5f,
          "Resident did not resume routing from the interior waypoint");

    cross(routeToDoor(83));
    entry = GetResidentMainAction(&actor);
    check(entry->type == ResidentRoomChange::Entering && actor.room == 1 && save.rooms[actor.id] == 1 &&
              actor.flags.Get(2) && entry->Change(0) && !actor.flags.Get(2) &&
              GetResidentMainAction(&actor)->type == 2,
          "Offscreen entry did not return the resident to the world map");
    scene.currentMode = -1;

    const ActionArgs invalid{2, {0, -1, 5, 83}, 0};
    exit = ReplaceResidentAction(4, actor.mainStorage, &actor, invalid);
    check(exit->Change(0) && GetResidentMainAction(&actor)->type == 15 && actor.room == 1,
          "Resident followed a door without a destination");
}

void verifyResidentWalk() {
    SaveGame save;
    SceneController scene;
    ResidentSlots slots;
    verifyFacilities(save);
    AwlCreateRoomActors("test", 1);
    auto& history = AwlResidentMapHistory();
    {
        // Borrow a slot during construction, then walk without a displayed model.
        constexpr int id = 2;
        SavedResident(&save, id)->taskType = 0;
        save.rooms[id] = 1;
        save.directions[id] = {0, 0, 1};
        slots.residents[id].active = true;
        Resident actor(ResolveEventActorId(id), 0);
        slots.residents[id].active = false;
        PlaceResidentAtLocation(&actor, 83);
        check(actor.room == 1 && history.Contains(1, 0), "Missing initial resident reservation");

        // World locations 83 and 84 are fixed destinations with keys 0 and 1.
        const ActionArgs args{2, {0, -1, -1, 84}, 0};
        auto* search = ReplaceResidentAction(2, actor.mainStorage, &actor, args);
        check(search->type == 2 && HasResidentRouteSearchLock(&actor),
              "Resident failed to acquire the route search lock");
        for (int step = 0; step < 16; ++step) {
            search->Handle(0);
            if (search->Change(0)) break;
        }
        auto* walk = GetResidentMainAction(&actor);
        check(walk->type == 3 && !HasResidentRouteSearchLock(&actor) &&
                  !history.Contains(1, 0) && history.Contains(1, 1),
              "Search did not transfer the reservation and release its lock");
        check(actor.waypointCount == 16, "Wrong waypoint count for the world map walk");
        const auto* movement = static_cast<ResidentWalk*>(walk);
        const Vec goal = actor.waypoints[actor.waypointCount - 1];
        const Vec start = actor.position;
        check(movement->path.points == actor.waypoints && movement->path.count == actor.waypointCount &&
                  movement->speed > 0 && movement->path.speed == movement->speed / 30,
              "Waypoint walking lost the resident's path or speed");
        walk->Handle(0);
        check(!walk->Change(0) && (actor.position.x != start.x || actor.position.z != start.z),
              "The first step did not advance the resident along the route");

        MapContact obstacle;
        const ContactTarget target{goal, 0, {}};
        check(obstacle.Check(actor.room, &goal, 3, &target) && obstacle.Attached(),
              "Could not occupy the destination");
        const Vec before = actor.position;
        walk->Handle(0x600);
        check(!walk->Change(0) && actor.position.x == before.x && actor.position.z == before.z,
              "A resident stepped into an occupied destination");
        obstacle.Remove();
        walk->Handle(0x600);
        check(walk->Change(0) && GetResidentMainAction(&actor)->type == 14 &&
                  actor.position.x == goal.x && actor.position.z == goal.z &&
                  save.positions[id].x == goal.x && save.positions[id].z == goal.z,
              "Walking failed to finish at the saved destination");
        verifyDoorway(actor, scene, save);
    }
    check(!history.Contains(1, 1), "Destroying the resident leaked its destination reservation");
    AwlDestroyRoomActors();
}

void verify(const awl::Disc& disc) {
    auto image = convert(disc.file("PathData.arc"), "PathData.arc").value();
    ARCHandle archive{};
    check(ARCInitHandle(image.data(), &archive) && archive.entryNum == 56, "Missing PTH maps");
    unsigned points = 0, links = 0, keys = 0;
    for (u32 i = 1; i < archive.entryNum; ++i) {
        const auto raw = disc.entry("PathData.arc", i);
        ARCFileInfo file{};
        check(ARCFastOpen(&archive, i, &file) && file.length == raw.size(), "Invalid PTH member");
        IdMapController map{};
        map.resource = static_cast<const IdResource*>(ARCGetStartAddrInMem(&file));
        const auto* data = map.Info();
        check(data->nodeCount == be32(raw, 4) && data->count == be32(raw, 12), "Invalid PTH counts");
        points += data->nodeCount;
        links += data->field08;
        keys += data->count;
        if (data->nodeCount) verifyRoute(map, 0, 0);
        for (u32 j = 0; j < data->nodeCount; ++j) {
            const auto at = j * sizeof(PathNode);
            const auto* node = map.NodeAt(at);
            check(node->x == awl::bef32(raw, data->nodeOffset + at) &&
                      node->z == awl::bef32(raw, data->nodeOffset + at + 4), "PTH position changed");
            for (u32 link = 0; link < node->count; ++link) {
                verifyRoute(map, at, be32(raw, data->field14 + node->links + link * sizeof(RouteStep)));
            }
        }
        for (u32 j = 0; j < data->count; ++j) {
            const auto* pair = map.PairAt(j * sizeof(IdPair));
            const auto at = data->offset + j * sizeof(IdPair);
            check(u32(pair->key) == be32(raw, at) && u32(pair->value) == be32(raw, at + 4) &&
                      FindRoutePointOffset(&map, pair->key) == u32(pair->value),
                  "PTH route lookup did not return the original byte offset");
        }
        for (std::size_t at = data->field14; at < data->offset; at += 4) {
            u32 value;
            std::memcpy(&value, reinterpret_cast<const u8*>(data) + at, sizeof(value));
            check(value == be32(raw, at), "PTH link target or cost changed");
        }
        ARCClose(&file);
    }
    check(points == 964 && links == 2792 && keys == 730, "Unexpected retail PTH totals");
    ResourceDirectory paths;
    check(paths.Open(image.data()) && gArchives->Mount(&paths), "Could not mount the route tables");
    verifyResidentWalk();
    gArchives->Unmount(&paths);
}

void malformed(Bytes raw) {
    for (const auto at : {4u, 16u, 28u + 12, 28u + 16, be32(raw, 20), be32(raw, 24) + 4}) {
        Buffer bad(raw.begin(), raw.end());
        bad.at(at) = 0xff;
        try {
            convert(bad, "path_WorldMap.pth");
        } catch (const std::runtime_error&) {
            continue;
        }
        throw std::runtime_error("Accepted an invalid PTH table, link or key");
    }
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    AwlCreateEraseManager("test", 1);
    const u32 allocations = lowArenaAllocationCount;
    verify(disc);
    verifyBlockBoundary();
    check(lowArenaAllocationCount == allocations, "Route search leaked a path block");
    malformed(disc.file("PathData.arc!path_WorldMap.pth"));
} catch (const std::exception& error) {
    std::cerr << "Route test failed. " << error.what() << '\n';
    return 1;
}
