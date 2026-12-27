#include "game/AnimalActors.h"
#include "game/BirdRecord.h"
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/FrameEvents.h"
#include "game/Horse.h"
#include "game/ItemGroups.h"
#include "game/List.inl"
#include "game/LivestockRecord.h"
#include "game/MapItemData.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/SavedPositions.h"

#include <cassert>
#include <cstring>

struct ItemMessage : FieldEvent {
    using FieldEvent::FieldEvent;
};

extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
void RestoreRoomAnimalPlacements(s32 room);
u8 IsPlacementBlockedByBarnStall(MapWorld*, s32 room, const Vec*);
s32 ResolveEventActorId(s32);
u8 IsGameTimeUnset(const GameTime*);
s32 AllocateAnimalActorId(AnimalActors*, s32 animal);
void ReleaseAnimalActorId(AnimalActors*, s32 actor);
s32 GetActorIdForAnimal(AnimalActors*, s32 animal);
s32 GetAnimalIdForActor(AnimalActors*, s32 actor);
Livestock* CreateCowRecord(AnimalData*, s32 kind, s32 id, s32 type);
Horse* CreateHorseRecord(AnimalData*, s32 id, s32 type);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32 kind, s32 id, s32 type);
BirdData* CreateBirdRecord(AnimalData*, s32 variant, s32 sex, s32 parent, s32 grade, s32 id, s32 type);
void InitializeStarterCowMilk(Livestock*);
s32 ChooseIdleCowActivity(Livestock*);
u8 IsCowMilkingWindowOpen(Livestock*);
u32 GetCowMilkQuantity(Livestock*);
u32 GetRemainingMapMilkCapacity(const MapItemDataManager*);
void RecordCowMilking(Livestock*);
void ResetCowAfterCalving(Livestock*);
u8 ShouldCowVisitMilkingStation(Livestock*);
u8 CanHandFeedHorse(const void*, s32 kind);
void HandFeedBird(BirdData*);
void ScheduleBirdRestDeadlines(BirdData*);
void ScheduleHenEgg(BirdData*);
void ApplyCompanionHandFeeding(CompanionData*, s32);
void ApplyCompanionTalkInteraction(CompanionData*, AnimalAction*, u8, u8);
void ApplyCompanionPetInteraction(CompanionData*, AnimalAction*, u8, u8);
void RestoreCompanionHealthFromAffection(CompanionData*);
s32 ChooseCompanionStandingMotion(CompanionData*);
}

namespace {
struct PlacementActor : PositionedActor {
    explicit PlacementActor(s32 id) : PositionedActor(id, 9, 0) {}
    ActorRoomChange placement{};

    s32 Receive(ItemMessage* event) override {
        assert(event->kind == ActorRoomChange::Kind && event->target == id && event->data);
        std::memcpy(&placement, reinterpret_cast<const void*>(event->data), sizeof(placement));
        return 0;
    }
};

void checkRoomPlacements(SaveGame& save, GameClock& clock) {
    ItemGroups groups;
    AnimalActors actors;
    auto* cow = CreateCowRecord(&save.animals, 1, -1, 6);
    auto* hen = CreateBirdRecord(&save.animals, 1, 1, -1, 1, -1, 6);
    assert(cow && hen);
    PlacementActor cowActor(AllocateAnimalActorId(&actors, cow->id));
    PlacementActor bird(AllocateAnimalActorId(&actors, hen->id));
    save.dogId = 40;
    save.catId = 44;
    PlacementActor dog(ResolveEventActorId(save.dogId));
    PlacementActor cat(ResolveEventActorId(save.catId));
    save.barn.Assign(5, cow->id);
    save.rooms[cow->id] = save.rooms[39] = 1;
    save.rooms[hen->id] = save.rooms[43] = 7;
    RestoreRoomAnimalPlacements(1);
    assert(cowActor.placement.room == 7 && cowActor.placement.position.x == 2.6f &&
           cowActor.placement.position.z == -13.0f && cowActor.placement.heading.x == axisWest.x);
    assert(dog.placement.room == 1 && dog.placement.position.x == 169.995697f);
    assert(!bird.placement.room && !cat.placement.room);

    hen->incubationTimer = clock;
    RestoreRoomAnimalPlacements(7);
    assert(cat.placement.room == 1 && cat.placement.position.x == 167.845795f);
    assert(!bird.placement.room);
    UnsetGameTime(&hen->incubationTimer);
    RestoreRoomAnimalPlacements(7);
    assert(bird.placement.room == 9 && bird.placement.position.z == -7.7f);
}

void checkStallBounds(Barn& barn) {
    const Vec point{-2.6f, 0.0f, -5.0f};
    barn.SetEnabled(0, 0);
    assert(!IsPlacementBlockedByBarnStall(nullptr, 7, &point));
    barn.SetEnabled(0, 1);
    assert(IsPlacementBlockedByBarnStall(nullptr, 7, &point));
    assert(!IsPlacementBlockedByBarnStall(nullptr, 1, &point));
}

void checkStarterCow() {
    GameClock clock;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    AnimalData animals;
    assert(CountLivestock(&animals) == 0);
    auto* cow = CreateCowRecord(&animals, 1, -1, 6);
    assert(cow && cow->id == 49 && cow->kind == 1);
    assert(CountLivestock(&animals) == 1 && FindAnimalRecord(&animals, 49) == cow);
    InitializeStarterCowMilk(cow);
    assert(cow->calving.ticks == clock.ticks && cow->calving.days == 8);
    assert(cow->specialFeed && cow->nextMilking.ticks == clock.ticks);
    assert(cow->milk.value > 0 && cow->milk.value <= cow->milk.maximum);
    assert(cow->field194 > clock && ChooseIdleCowActivity(cow) == 7);
    assert(!cow->Sick() && cow->Affection() == 1000);
    assert(IsCowMilkingWindowOpen(cow));
    cow->milk.Set(401);
    assert(GetCowMilkQuantity(cow) == 5);
    cow->stress.Fill();
    assert(GetCowMilkQuantity(cow) == 3);
    RecordCowMilking(cow);
    assert(cow->milked && cow->nextMilking > clock && !IsCowMilkingWindowOpen(cow));
    cow->milked = 0;
    cow->nextMilking = clock;
    cow->calving.days = 42;
    assert(!IsCowMilkingWindowOpen(cow));

    clock.AddHours(1);
    cow->pregnancy = clock;
    cow->orderedPregnancy = cow->notified = 1;
    ResetCowAfterCalving(cow);
    assert(IsGameTimeUnset(&cow->pregnancy));
    assert(!cow->orderedPregnancy && !cow->notified && !cow->naturalPregnancy);
    assert(cow->calving.ticks == clock.ticks && cow->calving.days == 0);
    assert(cow->nextMilking.ticks == clock.ticks && ShouldCowVisitMilkingStation(cow));
    clock.Set(0, 0, 0, 0, 12, 0, 1);
    assert(!ShouldCowVisitMilkingStation(cow));
}

void checkMilkCapacity() {
    MapItemDataManager items;
    assert(GetRemainingMapMilkCapacity(&items) == 80);
    items.count = 79;
    assert(GetRemainingMapMilkCapacity(&items) == 1);
    items.count = 80;
    assert(GetRemainingMapMilkCapacity(&items) == 0);
}

void checkFeeding() {
    GameClock clock;
    AnimalData animals;
    auto* horse = CreateHorseRecord(&animals, -1, 6);
    assert(horse && horse->kind == 27 && horse->id == 49);
    horse->stamina.Set(500);
    assert(!CanHandFeedHorse(horse, 3) && CanHandFeedHorse(horse, 4));
    horse->stamina.Set(400);
    assert(CanHandFeedHorse(horse, 3));

    auto* sheep = CreateSheepOrGoatRecord(&animals, 24, -1, 6);
    assert(sheep && sheep->id == 50 && sheep->kind == 24);
    assert(sheep->timeE8 > clock && ChooseCompanionStandingMotion(sheep) == 10);
    sheep->feed.Reset();
    ApplyCompanionHandFeeding(sheep, 3);
    assert(sheep->handFed && sheep->feed.value > 0);

    auto* bird = CreateBirdRecord(&animals, 1, 1, -1, 1, -1, 6);
    assert(bird && bird->id == 57 && CountBirds(&animals) == 1);
    bird->feed.Reset();
    const s32 affection = bird->affection.value;
    HandFeedBird(bird);
    assert(bird->handFed && bird->feed.value == bird->feed.maximum);
    assert(bird->affection.value > affection && bird->affection.value <= bird->affection.maximum);
}

void checkAssignments(AnimalActors& actors, s32 firstAnimal, s32 firstActor) {
    for (s32 i = 0; i < 8; ++i) {
        const s32 animal = firstAnimal + i;
        const s32 actor = firstActor + i;
        assert(GetAnimalIdForActor(&actors, actor) == -1);
        assert(AllocateAnimalActorId(&actors, animal) == actor);
        assert(GetAnimalIdForActor(&actors, actor) == animal);
        assert(GetActorIdForAnimal(&actors, animal) == actor);
        assert(actors.FindActor(animal) == actor);
    }
    ReleaseAnimalActorId(&actors, firstActor + 3);
    assert(actors.FindActor(firstAnimal + 3) == 0);
    assert(AllocateAnimalActorId(&actors, firstAnimal + 3) == firstActor + 3);
}

void checkDailyCare() {
    GameClock clock;
    clock.Set(0, 0, 0, 1, 5, 0, 0);
    AnimalData animals;
    auto* hen = CreateBirdRecord(&animals, 1, 1, -1, 1, -1, 6);
    assert(hen);
    ScheduleBirdRestDeadlines(hen);
    assert(!IsGameTimeUnset(&hen->shortDeadline) && !IsGameTimeUnset(&hen->longDeadline));
    assert(hen->shortDeadline > clock && hen->longDeadline > hen->shortDeadline);
    hen->count.Set(1);
    ScheduleHenEgg(hen);
    assert(!IsGameTimeUnset(&hen->eggDeadline) && hen->eggDeadline > clock);
    assert(hen->count.value == 1);

    auto* goat = CreateSheepOrGoatRecord(&animals, 26, -1, 6);
    assert(goat && !goat->talked && !goat->petted);
    const s32 affection = goat->affection.value;
    AnimalAction action{};
    ApplyCompanionTalkInteraction(goat, &action, 0, 0);
    assert(goat->talked && !goat->petted && goat->affection.value == affection + 10);
    ApplyCompanionPetInteraction(goat, &action, 0, 0);
    assert(goat->petted && goat->affection.value == affection + 25);
    goat->health.Reset();
    goat->affection.Set(340);
    RestoreCompanionHealthFromAffection(goat);
    assert(goat->health.value == 48);
}
} // namespace

int main() {
    alignas(32) static u8 arena[1024 * 1024]{};
    Memory::InitializeWithArena(arena, sizeof(arena), arena + sizeof(arena), sizeof(arena));
    checkStarterCow();
    checkMilkCapacity();
    checkFeeding();
    checkDailyCare();
    for (int scene = 0; scene < 3; ++scene) {
        {
            AnimalActors actors;
            assert(gAnimalActors == &actors);
            // Each pool allocates a slot table and storage for eight actors.
            assert(highArenaAllocationCount == 4);
            assert(AllocateAnimalActorId(&actors, 0x30) == 0);
            assert(AllocateAnimalActorId(&actors, 0x41) == 0);
            checkAssignments(actors, 0x31, 0x28);
            checkAssignments(actors, 0x39, 0x30);
            assert(actors.FindActor(0x31) == 0x28);
        }
        assert(!gAnimalActors);
        assert(highArenaAllocationCount == 0 && lowArenaAllocationCount == 0);
    }
    GameClock clock;
    TaskManager tasks;
    SaveGame save;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    checkRoomPlacements(save, clock);
    checkStallBounds(save.barn);
}
