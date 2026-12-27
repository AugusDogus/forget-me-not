#include "disc.h"
#include "game/EventCommands.h"
#include "game/FrameEvents.h"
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

extern "C" {
bool CheckRequiredEventActors(u32, u32, u32, u32, u32);
bool CheckEventRoomExclusions(u32, u32, u32, u32, u32, u32);
bool CheckEventSpecificConditions(s32);
u8 CanStartResidentLocationInteraction(s32);
void ClearPendingTopic(EventFlags*, u32);
bool IsEventGroupEnabled(s32);
bool MatchesEventSeenFlag(u32, u32);
bool MatchesEventConditionFlag(u32, u32);
bool MatchesEventCarryRestriction(u32);
bool MatchesEventPlayerFlagRestriction(u32);
void MarkEventCompleted(EventFlags*, u32);
bool LoadChapterEventArchives(EventManager*, u32);
void PrepareResidentDialogue(s32, u8);
s32 SelectResidentOpeningDialogue(s32, s32*, s32*);
s32 SelectResidentTimeGreeting(s32, s32*, s32*);
bool TryStartEventIfAllowed(EventManager*, s32, s32, s32);
bool TryStartEventById(EventManager*, s32, s32, s32);
void PrepareChapterOpening(SceneController*);
s32 UpdateEventManager(EventManager*, u32);
}

namespace {
void checkFlags(SaveGame& save, EventInterpreter& script) {
    auto& flags = save.eventFlags;
    script.shift = 0;
    const auto command = [&](s32 id, s32 index, s32 value = 0, s32 amount = 0) {
        EventArgs args{};
        args.values[0].integer = index;
        args.values[1].integer = value;
        args.values[2].integer = amount;
        assert(DispatchEventCommand(&script, id, &args) == 0);
    };
    const auto result = [&] {
        assert(script.depth == 1);
        script.Drop();
        return script.stack[1];
    };
    command(147, 66, 3);
    command(149, 66);
    assert(result() == 3 && flags.counters[EventFlags::SpouseChoice] == 3);
    command(152, 52, 66);
    assert(result() == 3);
    for (s32 enabled : {1, 0}) {
        command(151, 44, 67, enabled);
        command(152, 44, 67);
        assert(result() == enabled && flags.story.Test(67) == enabled);
        command(148, 309, enabled);
        command(150, 309);
        assert(result() == enabled && MatchesEventConditionFlag(309, 0) == enabled);
        assert(MatchesEventConditionFlag(309, 1) != enabled);
        command(152, 51, 309);
        assert(result() == enabled);
        command(202, 48, enabled);
        command(203, 48);
        assert(result() == enabled && flags.greetings.Test(48) == enabled);
    }
    MarkEventCompleted(&flags, 322);
    assert(MatchesEventSeenFlag(322, 0) && !MatchesEventSeenFlag(322, 1));
    command(152, 53, 322);
    assert(result() == 1);
    flags.Clear();
    assert(!MatchesEventSeenFlag(322, 0) && flags.counters[66] == 0);
    command(151, 24, 0, save.player.stamina.maximum + 20);
    command(152, 24);
    assert(result() == save.player.stamina.maximum);
    command(151, 25, 0, save.player.mood.minimum - 20);
    command(152, 25);
    assert(result() == save.player.mood.minimum);
    command(151, 49, 7, 117);
    command(152, 49, 7);
    assert(result() == 100 && SavedResident(&save, 7)->mood == 100);
}

void checkConditions(SaveGame& save, SceneController& scenes) {
    save.player.item = FirstSeed;
    assert(!MatchesEventCarryRestriction(0) && MatchesEventCarryRestriction(1));
    save.player.item = NoItem;
    save.player.carried = 39;
    assert(!MatchesEventCarryRestriction(0));
    save.player.carried = 0;
    assert(MatchesEventCarryRestriction(0));
    save.player.staminaResting = true;
    assert(!MatchesEventPlayerFlagRestriction(0) && MatchesEventPlayerFlagRestriction(1));
    save.player.staminaResting = false;
    save.rooms[2] = 3;
    save.rooms[3] = 4;
    assert(CheckRequiredEventActors(3, 4, 2, 3, 63));
    assert(!CheckRequiredEventActors(3, 0, 2, 3, 63));
    assert(!CheckEventRoomExclusions(3, 4, 2, 63, 63, 1));
    assert(CheckEventRoomExclusions(3, 0, 3, 63, 63, 0));
    save.spouse = 2;
    assert(CheckEventSpecificConditions(57));
    save.rooms[2] = 5;
    assert(!CheckEventSpecificConditions(57) && !CheckEventSpecificConditions(104));
    save.spouse = -1;
    auto& flags = save.eventFlags;
    save.partnerAffection[2].points = 100;
    assert(CheckEventSpecificConditions(11));
    flags.counters[66] = 1;
    flags.counters[67] = 3;
    auto* resident = SavedResident(&save, 2);
    resident->taskType = 0;
    assert(!CheckEventSpecificConditions(11) && CheckEventSpecificConditions(6));
    resident->taskType = 1;
    assert(!CheckEventSpecificConditions(6));
    auto* delivery = SavedResident(&save, 7);
    delivery->dailySchedule = 7;
    assert(CheckEventSpecificConditions(334));
    delivery->dailySchedule = 8;
    assert(!CheckEventSpecificConditions(334));
    scenes.lastMode = 3;
    assert(!CheckEventSpecificConditions(325));
    flags.story.Set(19);
    assert(CheckEventSpecificConditions(325));
    scenes.lastMode = -1;
    assert(!CheckEventSpecificConditions(325));
    assert(CheckEventSpecificConditions(322));
    assert(!CheckEventSpecificConditions(375));
    assert(!CheckEventSpecificConditions(379));
    assert(!CheckEventSpecificConditions(380));
    flags.pending.Set(0);
    auto* visitor = SavedResident(&save, 36);
    visitor->introduced = 1;
    visitor->field12 = 9;
    assert(!CanStartResidentLocationInteraction(36));
    ClearPendingTopic(&flags, 0);
    assert(!flags.pending.Test(0));
    flags.Clear();
}

void checkTakakuraIntroduction(SaveGame& save, SceneController& scenes) {
    RoomActors actors{};
    auto* previous = roomActors;
    roomActors = &actors;
    PrepareResidentDialogue(7, 0);
    roomActors = previous;
    auto* resident = SavedResident(&save, 7);
    resident->mood = 50; // Always above the 1 to 30 refusal roll.
    s32 bank = -1, line = -1;
    assert(SelectResidentOpeningDialogue(7, &bank, &line) == 4 * 6);
    assert(bank == 35 && line == 153 && resident->introduced && resident->greeted);
    assert(SelectResidentOpeningDialogue(7, &bank, &line) == -1);
    const int mode = scenes.currentMode;
    scenes.currentMode = 1;
    assert(SelectResidentTimeGreeting(7, &bank, &line) == -1);
    resident->greeted = 0;
    assert(SelectResidentTimeGreeting(7, &bank, &line) == 7 * 6);
    assert(bank == 35 && line == 167 && resident->greeted);
    scenes.currentMode = mode;

    // A low mood selects one of two topics according to energy.
    resident->mood = 0;
    resident->energy = 1;
    assert(SelectResidentOpeningDialogue(7, &bank, &line) == 5 * 6);
    resident->energy = 100000;
    assert(SelectResidentOpeningDialogue(7, &bank, &line) == 6 * 6);
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    AwlCreateEraseManager("event_flags", 1);
    SceneController scenes;
    Weather weather;
    RuntimeState state;
    SaveGame save;
    EventManager manager;
    checkFlags(save, manager.script);
    checkConditions(save, scenes);
    assert(LoadChapterEventArchives(&manager, 0));
    assert(manager.script.Idle() && manager.state == 2);
    checkTakakuraIntroduction(save, scenes);
    state.field3F0 = true;
    assert(!IsEventGroupEnabled(0) && IsEventGroupEnabled(1));
    assert(!TryStartEventIfAllowed(&manager, 1, 0, 0));
    state.field3F0 = false;
    assert(IsEventGroupEnabled(0) && !TryStartEventById(&manager, 0, 0, 0));

    gClock->running = true;
    PrepareChapterOpening(&scenes);
    assert(scenes.restrictTasks && manager.state == 0);
    assert(UpdateEventManager(&manager, 0x800) == 0);
    assert(manager.state == 1 && manager.eventId == 1 && manager.type == 12);
    assert(manager.paused && !gClock->running);
    assert(manager.script.status == ScriptTask::Running && manager.script.pc == 0);
    assert(manager.script.codeCount && manager.script.shift == 7);
    assert(state.field1C == 59 && state.field24 == -1);
    assert(!TryStartEventById(&manager, 2, 0, 0) && manager.eventId == 1);
    assert(manager.script.BeginUpdate(0x800) == 0);
    assert(manager.script.pc == 24 && manager.script.status == ScriptTask::Running);
    assert(scenes.nextScene == 4 && scenes.nextMode == 1 && gClock->Hour() == 11);
    gTasks->DrawQueue::Clear();
}
