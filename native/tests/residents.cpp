#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "game/SaveGame.h"
#include "game/Task.h"

#include <cassert>

extern "C" {
void InitializeChapterResidents(RoomActors*, u32);
s32 GetResidentTraitIndex(s32);
bool CheckResidentActivityCondition(s32 condition, s32 actor, s32 variant, s32 value);
void SetChildInterestFlags(RoomActors*, u32);
void ClearChildInterestFlags(RoomActors*);
bool IsChildInterestType4Pending(const RoomActors*);
u32 IsChildInterestType3Pending(const RoomActors*);
}

int main() {
    Memory::Initialize();
    TaskManager tasks;
    GameClock clock;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    SaveGame save;
    RoomActors actors{};
    SetChildInterestFlags(&actors, 0x21);
    assert(IsChildInterestType4Pending(&actors) && IsChildInterestType3Pending(&actors));
    for (auto* resident : actors.residents) assert(!resident);
    ClearChildInterestFlags(&actors);
    assert(!IsChildInterestType4Pending(&actors) && !IsChildInterestType3Pending(&actors));
    assert(CheckResidentActivityCondition(1, 1, 84, -1));
    assert(!CheckResidentActivityCondition(1, 1, 73, -1));
    assert(CheckResidentActivityCondition(12, 9, 10, -1));
    auto& child = save.childStats;
    child.first = 19;
    child.second = 27;
    child.third = 65;
    child.dailyChildInteractionCount = 7;
    InitializeChapterResidents(&actors, 0);
    assert(child.first == 19 && child.second == 27 && child.third == 65);
    assert(!child.dailyChildInteractionCount && child.entries[ChildStats::Farming].interest == 100);
    assert(SavedResident(&save, 1)->taskType == 0 && SavedResident(&save, 18)->taskType == 1);
    assert(SavedResident(&save, 36)->taskType == 1);

    clock.Set(1, 0, 0, 0, 5, 0, 0);
    save.spouse = 3;
    InitializeChapterResidents(&actors, 1);
    assert(GetResidentTraitIndex(1) == 42 && GetResidentTraitIndex(3) == 40);
    assert(child.entries[ChildStats::Farming].interest == 0);
    assert(child.entries[ChildStats::Athletics].interest == 100);
    assert(SavedResident(&save, 1)->taskType == 1 && SavedResident(&save, 18)->taskType == 0);
    assert(SavedResident(&save, 4)->taskType == 0);

    save.spouse = 4;
    InitializeChapterResidents(&actors, 1);
    assert(GetResidentTraitIndex(1) == 43 && GetResidentTraitIndex(4) == 41);
    assert(child.entries[ChildStats::Art].interest == 100);
    assert(SavedResident(&save, 4)->taskType == 1);

    clock.Set(2, 0, 0, 0, 5, 0, 0);
    assert(CheckResidentActivityCondition(1, 1, 73, -1));
    assert(!CheckResidentActivityCondition(12, 9, 10, -1));
    clock.Set(5, 0, 0, 0, 5, 0, 0);
    assert(CheckResidentActivityCondition(1, 1, 69, -1));
    assert(CheckResidentActivityCondition(18, 13, 0, -1));
}
