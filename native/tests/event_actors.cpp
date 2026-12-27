#include "disc.h"
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#include "game/List.inl"
#include "game/ResidentSlots.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

void InitializeGame();

extern "C" {
extern RingBuffer lbl_802F320C, lbl_802F323C;
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
void InitializeEventCharacterPools(u32);
void ReleaseEventCharacterPools();
u32 CountFreeRingBufferSlots(RingBuffer*);
s32 GetItemModelSize();
bool IsActorControlledByEvent(EventInterpreter*, s32);
void RemoveEventActor(EventInterpreter*, s32);
bool AppendEventActorWaypoint(Cast::Actor*, const Vec*);
void StartEventActorPath(Cast::Actor*, f32);
void ClearEventActorPath(Cast::Actor*);
s32 CountRemainingEventActorWaypoints(const Cast::Actor*);
void AdvanceWaypointPath(Cast::Path*, u32);
const Vec* GetWaypointPathPosition(Cast::Path*);
const Vec* GetWaypointPathHeading(Cast::Path*);
void StartEventActorTurn(Cast::Actor*, f32, f32);
s32 IsEventActorTurnComplete(const Cast::Actor*);
Vec* GetEventActorPosition(ItemGroup59*);
Vec* GetEventActorDirection(ItemGroup59*);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkMovement(Cast::Actor* actor) {
    actor->suppress = true;
    *GetEventActorPosition(actor) = {1, 0, 2};
    *GetEventActorDirection(actor) = {0, 0, 1};
    for (int i = 0; i < 8; ++i) {
        Vec point{3.f + 2.f * i, 0, 2};
        check(AppendEventActorWaypoint(actor, &point), "Rejected an available waypoint");
    }
    check(!AppendEventActorWaypoint(actor, &actor->position), "Path exceeded its eight waypoints");
    StartEventActorPath(actor, 30.f);
    check(actor->state == 2 && actor->waypointCount == 8 && actor->path.speed == 1.f &&
              CountRemainingEventActorWaypoints(actor) == 8,
          "Path did not start at the expected per-frame speed");
    AdvanceWaypointPath(&actor->path, 1);
    const Vec& position = *GetWaypointPathPosition(&actor->path);
    const Vec& heading = *GetWaypointPathHeading(&actor->path);
    check(position.x == 2 && position.z == 2 && heading.x == 1 && heading.z == 0,
          "The first waypoint step lost the actor's position or heading");
    AdvanceWaypointPath(&actor->path, 1);
    check(CountRemainingEventActorWaypoints(actor) == 7, "Reached waypoint was not consumed");
    ClearEventActorPath(actor);
    check(actor->state == 1 && !actor->waypointCount && !actor->path.points && !actor->path.count,
          "Clearing the path did not return the actor to idle");

    StartEventActorTurn(actor, 0.5f, 0.25f);
    check(actor->state == 3 && !IsEventActorTurnComplete(actor), "Actor turn did not start");
    actor->BeginUpdate(0);
    check(!IsEventActorTurnComplete(actor) && std::abs(actor->turn.rotation.y - 0.25f) < 1e-5f,
          "Turn did not advance by one step");
    actor->BeginUpdate(0);
    check(IsEventActorTurnComplete(actor) && std::abs(actor->direction.x - std::sin(0.5f)) < 1e-5f,
          "Turn did not reach the target heading");
    actor->Tick(0);
    gTasks->UpdateQueue::Clear();
    check(actor->state == 1, "Completed turn did not return to idle");
}

void checkCast(ResidentSlots& residents) {
    auto& actors = lbl_802F320C;
    auto& items = lbl_802F323C;
    constexpr auto stride = std::max({sizeof(Cast::Actor), sizeof(Cast::Resident),
                                      sizeof(Cast::GroupActor), sizeof(Cast::SmallActor),
                                      sizeof(Cast::Visitor), sizeof(Cast::Extra)});
    check(actors.stride == stride && items.stride == u32(GetItemModelSize()),
          "The event pools do not match native actor and item sizes");
    EventInterpreter event;
    check(event.Idle() && event.actorCount == 65 && !event.hidden.Get(1) &&
              event.actors.head.next == &event.actors.tail,
          "The event interpreter did not initialize an empty cast");

    // Supply already active model slots to exercise the borrowing path without
    // loading a chapter's character resources or starting animation playback.
    for (int id = 1; id <= 15; ++id) {
        auto& slot = residents.residents[id];
        slot.active = true;
        auto* actor = new ("test", id) Cast::Actor(id);
        check(actor && actor->id == id && actor->ActorId::id == 320 + id &&
                  actor->model == &slot && !actor->ownsModel && actor->held &&
                  actor->path.cursor && !actor->waypointCount && actor->state == 0,
              "Event character lost its identity, model, held item or path");
        event.actors.Append(actor);
        check(event.Find(id) == actor && !IsActorControlledByEvent(&event, id),
              "An unscheduled actor is missing or already controlled");
        gTasks->Register(actor, id + 0xc000);
        check(IsActorControlledByEvent(&event, id) && !actor->BeginUpdate(0) &&
                  !actor->Tick(0) && !actor->EndUpdate(0),
              "Scheduled event character did not dispatch its initial state");
        if (id == 1) checkMovement(actor);
    }

    auto& animal = residents.animals[49 - 39];
    animal.active = true;
    auto* last = new ("test", 16) Cast::GroupActor(49, 26, 3, 2, 4, 5);
    check(last && last->model == &animal && !last->held && last->kind == 26 &&
              last->group == 2 && last->variant == 3 && last->clip == 5,
          "The final actor slot cannot hold the livestock subclass");
    event.actors.Append(last);
    check(!CountFreeRingBufferSlots(&actors) && CountFreeRingBufferSlots(&items) == 1 &&
              !Cast::Actor::operator new(sizeof(Cast::Actor), "test", 17),
          "Exhausted actor pool accepted an extra character");
    RemoveEventActor(&event, 49);
    check(!event.Find(49) && CountFreeRingBufferSlots(&actors) == 1,
          "Removing the livestock actor did not free exactly one slot");
    event.Reset();
    check(event.Idle() && event.actors.head.next == &event.actors.tail &&
              CountFreeRingBufferSlots(&actors) == 16 && CountFreeRingBufferSlots(&items) == 16,
          "Reset left characters, tasks or held items in the cast");
    animal.active = false;
    for (int id = 1; id <= 15; ++id) residents.residents[id].active = false;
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
    ResidentSlots residents;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    for (int i = 0; i < 2; ++i) {
        InitializeEventCharacterPools(16);
        checkCast(residents);
        ReleaseEventCharacterPools();
        check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
              "Releasing the event pools leaked game memory");
    }
} catch (const std::exception& error) {
    std::cerr << "Event actor test failed. " << error.what() << '\n';
    return 1;
}
