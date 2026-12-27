#include "disc.h"
#include "game/CharacterProfile.h"
#include "game/EventInterpreter.h"
#include "game/FrameEvents.h"
#include "game/ResidentGifts.h"
#include "game/RoomActors.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Weather.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"

#include <cassert>

void InitializeGame();
struct ResidentSleep;
struct Livestock;
extern "C" {
bool LoadChapterEventArchives(EventManager*, u32);
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);
bool HasChildPreferredResident(u32);
bool IsActorAtFarm(s32);
s32 PickChildPreferredResident(u32);
void SelectResidentGiftPreferences(ResidentProfiles::PreferenceView*, s32);
u32 GetAverageResidentAffinity(RoomActors*);
s32 CalculateNamiAffectionChange(ResidentSleep*);
s32 ApplyResidentDialogueAction(s32, s32, Cast::Actor*, Cast::Actor*);
bool UpdateResidentDialogueAction(s32, s32, Cast::Actor*, Cast::Actor*);
s32 ApplyChildDialogueAction(u32, Cast::Actor*, Cast::Actor*);
s32 SelectChildConversationTopic(s32*, s32*);
s32 SelectChildGreeting(s32*, s32*);
s32 SelectChildAffinityDialogue(s32*, s32*);
extern s32 offerItem, heldItem;
extern u16 actionStep;
void PrepareResidentDialogue(s32, u8);
s32 SelectResidentConversation(s32, s32*, s32*);
void ResolveFirstDialogueReply(s32, u32, s32*, s32*);
void ResolveSecondDialogueReply(s32, u32, s32*, s32*);
}

static void checkFamilyProfiles(SaveGame& save, RuntimeState& state, RoomActors& actors) {
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    auto* child = SavedResident(&save, 1);
    // The conversation threshold follows the child's room even when the player stays home.
    save.rooms[0] = 3;
    save.rooms[1] = 14;
    assert(!IsActorAtFarm(1));
    save.rooms[1] = 13;
    assert(IsActorAtFarm(1));
    save.rooms[1] = 3;
    assert(IsActorAtFarm(1));
    child->AssignProfile(1);
    for (int spouse : {2, 3, 4}) {
        save.spouse = spouse;
        assert(CharacterProfile::Index(1) == spouse - 2);
        assert(child->ActorDefaultA() == 50);
        ResidentProfiles::PreferenceView gifts;
        SelectResidentGiftPreferences(&gifts, 1);
        assert(gifts.record == &residentGiftPreferences[1].records[spouse - 2]);
    }

    // With Nami as the parent, only resident 35 qualifies outside the family.
    assert(child->ActorProfileValue() == 100);
    assert(!HasChildPreferredResident(81) && HasChildPreferredResident(80));
    for (int i = 0; i < 8; ++i) assert(PickChildPreferredResident(80) == 35);

    save.spouse = 2;
    state.field3F1 = false;
    state.field3F3 = true;
    assert(child->ConditionalProfileValue() == 30);
    state.field3F1 = true;
    child->savedValue = 75;
    assert(child->ConditionalProfileValue() == 75);
    assert(CreateCowRecord(&save.animals, 1, -1, 6));
    assert(child->RecordValue49() == 40);

    for (auto& resident : save.residents) resident.taskType = 0;
    child->taskType = 1;
    auto* spouse = SavedResident(&save, save.spouse);
    spouse->taskType = 2;
    spouse->savedValue = 35;
    assert(GetAverageResidentAffinity(&actors) == 55);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    AwlCreateEraseManager("courtship", 1);
    SceneController scenes;
    Weather weather;
    RuntimeState state;
    SaveGame save;
    EventManager events;
    assert(LoadChapterEventArchives(&events, 0));
    RoomActors actors{};
    roomActors = &actors;
    scenes.currentMode = 1;
    save.player.item = 1311; // Blue Feather

    // The daily bonus uses three byte-sized talk counts and the residents' combined friendship.
    for (const int actor : {20, 21, 23}) {
        auto* resident = SavedResident(&save, actor);
        resident->savedValue = 60;
        resident->talkCount = 0;
    }
    assert(CalculateNamiAffectionChange(nullptr) == 0);
    SavedResident(&save, 20)->talkCount = 24;
    assert(CalculateNamiAffectionChange(nullptr) == 4);

    struct Proposal {
        s32 actor, bank, event, declined, refused, reply;
    };
    const Proposal proposals[] = {{2, 31, 28, 32, 35, 6}, {3, 22, 20, 31, 34, 6}, {4, 23, 12, 30, 33, 4}};
    for (const auto& [actor, bank, event, declined, refused, reply] : proposals) {
        PrepareResidentDialogue(actor, 0);
        auto& partner = save.partnerAffection[actor - 2];
        auto& flags = save.eventFlags.active;
        s32 page = -1, line = -1;
        assert(SelectResidentConversation(actor, &page, &line) == 948);
        assert(page == bank && line == 1);
        ResolveSecondDialogueReply(actor, 948, &page, &line);
        assert(partner.flags.Get(5) && flags.Test(declined));
        flags.Clear();
        partner.flags.Clear();

        // A proposal below 80 points is refused. At 80 the actual chapter event starts.
        partner.points = 79;
        ResolveFirstDialogueReply(actor, 948, &page, &line);
        assert(page == bank && line == reply && events.script.Idle());
        assert(partner.flags.Get(6) && flags.Test(refused));
        flags.Clear();
        partner.flags.Clear();
        assert(ApplyResidentDialogueAction(actor, 51, nullptr, nullptr) == 0);
        assert(partner.points == 80);
        ResolveFirstDialogueReply(actor, 948, &page, &line);
        assert(page == bank && line == -1 && events.eventId == event);
        assert(events.script.status == ScriptTask::Running);
        events.script.Reset();
    }
    // An offer already in hand skips stowing and retrieving it from the rucksack.
    save.player.item = FirstSeed;
    PrepareResidentDialogue(2, 0);
    offerItem = save.player.item;
    assert(UpdateResidentDialogueAction(2, 12, nullptr, nullptr));
    assert(heldItem == offerItem && actionStep == 3);

    // The child talks about a nearby parent with high mood and low energy.
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    assert(LoadChapterEventArchives(&events, 1));
    save.player.item = NoItem;
    save.spouse = 2;
    state.field3F1 = false;
    state.field578 = save.spouse;
    SavedResident(&save, save.spouse)->mood = 100;
    SavedResident(&save, save.spouse)->energy = 0;
    save.childStats.first = 0;
    save.childStats.second = 100;
    save.childStats.third = 100;
    PrepareResidentDialogue(1, 0);
    s32 bank = -1, line = -1;
    assert(SelectChildConversationTopic(&bank, &line) / 6 == 280 && line >= 0);
    SavedResident(&save, save.spouse)->energy = 100000;
    assert(SelectChildConversationTopic(&bank, &line) / 6 == 282 && line >= 0);

    auto* child = SavedResident(&save, 1);
    child->taskType = 2;
    child->greeted = 0;
    child->mood = 100;
    assert(SelectChildGreeting(&bank, &line) >= 0 && child->greeted);
    assert(SelectChildGreeting(&bank, &line) == -1);
    assert(SelectChildAffinityDialogue(&bank, &line) / 6 == 272);
    child->mood = 0;
    assert(SelectChildAffinityDialogue(&bank, &line) / 6 == 274);

    // The child's response awards art ability and scholarship interest independently.
    auto& art = save.childStats.entries[ChildStats::Art];
    auto& scholarship = save.childStats.entries[ChildStats::Scholarship];
    art.abilityPoints = 100;
    scholarship.interestPoints = 200;
    assert(ApplyChildDialogueAction(134, nullptr, nullptr) == 0);
    assert(art.abilityPoints == 50100 && scholarship.interestPoints == 90200);

    // A nearby villager selects a 16-bit line. The event interpreter uses
    // the complete returned value as the index for its next action.
    gClock->Set(3, 0, 0, 0, 6, 0, 0);
    assert(LoadChapterEventArchives(&events, 3));
    PrepareResidentDialogue(1, 0);
    state.field578 = 7;
    child->mood = 100;
    const auto action = SelectChildConversationTopic(&bank, &line);
    assert(bank == 47 && action == line && (line == 64 || line == 96));
    checkFamilyProfiles(save, state, actors);
    roomActors = nullptr;
}
