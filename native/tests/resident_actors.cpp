#include "disc.h"
#include "game/DayTimer.h"
#include "game/EventInterpreter.h"
#include "game/FieldEvent.h"
#include "game/FrameEvents.h"
#include "game/LoadQueue.h"
#include "game/ResidentBehavior.h"
#include "game/ResidentChild.h"
#include "game/ResidentLocations.h"
#include "game/ResidentSchedules.h"
#include "game/ResidentSlots.h"
#include "game/ResidentTarget.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/SavedPositions.h"
#include "game/Scene.h"
#include "game/Weather.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"

#include <algorithm>
#include <cassert>

struct CompanionData;
struct BirdData;
struct TargetArgs {
    s32 type;
    ResidentTarget target;
};

void InitializeGame();
extern "C" {
void AwlCreateRoomActors(const char*, int);
void AwlDestroyRoomActors();
void InitializeChapterResidents(RoomActors*, u32);
void CreateResidentActors(RoomActors*, s32);
void DestroyResidentActors(RoomActors*);
bool IsActorAtFarm(s32);
void ChangeResidentActivity(Resident*, s32);
void SetResident4Bedtime(RoomActors*);
void UpdateChildStatsFromActivity(Resident*);
void LoadChapterMotionSlots();
void LoadCharacterDesignData();
void LoadCommonFaceAnimations();
void ReleaseCharacterDesignData();
void ReleaseSharedFaceAnimations();
void ReleaseAllMotionSlots();
void LoadPathDataArchive(ResourceArchive*);
void ClosePathDataArchive(ResourceArchive*);
extern ResourceArchive* gPathDataArchive;
s32 ResolveEventActorId(s32);
s32 SendActorMessage(FieldEvent*);
bool LoadChapterEventArchives(EventManager*, u32);
void PrepareResidentDialogue(s32, u8);
s32 SelectResidentConversation(s32, s32*, s32*);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32, s32, s32);
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
s32 ResolveLocationTargetActor(s32, s32, const Vec*);
ResidentAction* ReplaceResidentAction(s32, void*, Resident*, const TargetArgs&);
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
}

static void finishTurn(ResidentAction* turn, int type = 7) {
    assert(turn->type == type);
    for (int frame = 0; frame < 100; ++frame) {
        assert(!turn->Handle(0));
        if (turn->Change(0)) return;
    }
    assert(false && "resident never finished turning");
}

static void checkConversations(Resident* actor, EventManager& events) {
    FieldEvent childInteraction(actor->ActorId::id, 13, ResolveEventActorId(0));
    assert(SendActorMessage(&childInteraction) == 3);
    FieldEvent talk(actor->ActorId::id, 6, ResolveEventActorId(8));
    assert(SendActorMessage(&talk) == 0);
    finishTurn(GetResidentSecondaryAction(actor));
    auto* response = GetResidentSecondaryAction(actor);
    assert(response->type == 8 && !response->Advance(false));
    assert(GetResidentSecondaryAction(actor)->type == 0);
    assert(GetResidentMainAction(actor)->type == 12);

    // A player prompt pauses event 403 until the resident is facing the player.
    FieldEvent prompt(actor->ActorId::id, 6, ResolveEventActorId(0));
    assert(SendActorMessage(&prompt) == 0);
    assert(GetResidentSecondaryAction(actor)->type == 7);
    FieldEvent ready(actor->ActorId::id, 28, ResolveEventActorId(0));
    assert(SendActorMessage(&ready) == 1);
    assert(events.eventId == 403 && events.first == actor->id && events.second == 0);
    assert(events.script.status == ScriptTask::Paused);
    finishTurn(GetResidentSecondaryAction(actor));
    assert(events.script.status == ScriptTask::Running);
    assert(GetResidentSecondaryAction(actor)->type == 9);
    events.script.Reset();
    assert(GetResidentSecondaryAction(actor)->Change(0));
    assert(GetResidentSecondaryAction(actor)->type == 0);
    assert(GetResidentMainAction(actor)->type == 12);
}

static void checkFallback(Resident* actor, int type) {
    TargetArgs args{};
    ResidentAction* main = ReplaceResidentAction(type, actor->mainStorage, actor, args);
    assert(main->type == type);
    FieldEvent talk(actor->ActorId::id, 6, ResolveEventActorId(27));
    assert(SendActorMessage(&talk) == 0);
    auto* turn = GetResidentSecondaryAction(actor);
    assert(turn->type == 7 && turn->resident == actor);
    const auto& target = static_cast<const ResidentTargetTurn*>(turn)->target;
    assert(target.id == 27 && (target.flags & 2) == 0);
    finishTurn(turn);
    auto* response = GetResidentSecondaryAction(actor);
    assert(response->type == 8 && !response->Advance(false));
    assert(GetResidentSecondaryAction(actor)->type == 0);
    assert(GetResidentMainAction(actor)->type == type);
}

static void checkChildInteraction(Resident* child, SaveGame& save, RuntimeState& state, EventManager& events) {
    // Watching the player adds interest in proportion to the child's mood.
    auto* record = SavedResident(&save, 1);
    record->mood = record->savedValue = 100;
    save.rooms[0] = save.rooms[1];
    save.positions[0] = save.positions[1];
    auto& art = save.childStats.entries[ChildStats::Art];
    art.ability = 0;
    art.interestPoints = 0;
    roomActors->childInterestFlags = 1;
    UpdateChildStatsFromActivity(child);
    assert(!roomActors->childInterestFlags);
    assert(art.interestPoints == 8596);

    // A child interaction in Chapter 3 selects a line, then restores the old motion.
    TargetArgs args{};
    const auto ticks = gClock->ticks;
    gClock->Set(2, 0, 0, 0, 6, 0, 0);
    const auto previous = static_cast<const ResidentPlaybackMode&>(*child);
    auto* dialogue = ReplaceResidentAction(25, child->secondaryStorage, child, args);
    FieldStateEvent ready(FieldEvent(child->ActorId::id, 28, ResolveEventActorId(0)));
    assert(dialogue->Event(&ready) == 0);
    assert(events.eventId == 404 && events.first == 48 && (events.second == 72 || events.second == 73));
    assert(dialogue->Change(0) && GetResidentSecondaryAction(child)->type == 0);
    assert(child->mode == previous.mode && child->variant == previous.variant);
    events.script.Reset();
    gClock->ticks = ticks;

    // Talking during a wait pauses the conversation until the child faces the player.
    save.positions[0].x += 1.0f;
    ChildWaitEntry{0, 0, previous}.Start(child, 19);
    auto* wait = GetResidentSecondaryAction(child);
    assert(state.field577 && !wait->Handle(0) && !wait->Change(0));
    FieldStateEvent talk(FieldEvent(child->ActorId::id, 6, ResolveEventActorId(0)));
    assert(wait->Event(&talk) == 0 && wait->Event(&ready) == 1);
    assert(!state.field577 && events.eventId == 403 && events.script.status == ScriptTask::Paused);
    finishTurn(GetResidentSecondaryAction(child), 18);
    wait = GetResidentSecondaryAction(child);
    assert(wait->type == 19 && state.field577 && child->direction.x > 0.99f);
    assert(events.script.status == ScriptTask::Running);
    events.script.Reset();
    save.positions[0].x += 2.0f;
    const auto mood = record->mood;
    assert(wait->Change(0) && !state.field577);
    assert(GetResidentSecondaryAction(child)->type == 20 && record->mood == mood - 1);
    ReplaceResidentAction(0, child->secondaryStorage, child, args);

    // While the child is held, each response consumes the player's ready signal once.
    const auto interactions = save.childStats.dailyChildInteractionCount;
    auto* hold = ReplaceResidentAction(22, child->mainStorage, child, args);
    assert(!hold->Handle(0) && state.field57C == 1 && roomActors->childHoldTicks == 1);
    for (int kind : {9, 19, 15}) {
        FieldStateEvent command(FieldEvent(child->ActorId::id, kind, ResolveEventActorId(0)));
        assert(hold->Event(&command) == 0);
        auto* response = GetResidentSecondaryAction(child);
        assert(response->type == 23);
        assert(response->Event(&ready) == 0 && response->Event(&ready) == 3);
    }
    assert(roomActors->xButtonCount == 1 && roomActors->yButtonCount == 1 && roomActors->stickUpCount == 1);
    assert(state.field584 == 1 && state.field588 == 1);
    ReplaceResidentAction(0, child->secondaryStorage, child, args);
    ReplaceResidentAction(24, child->mainStorage, child, args);
    assert(state.field57C == -1 && !roomActors->childHoldTicks && !state.field584 && !state.field588);
    assert(save.childStats.dailyChildInteractionCount == interactions + 1);
}

static void checkAnimalInteraction(Resident* walker, SaveGame& save) {
    // A missing target cancels the action.
    TargetArgs args{1, {-1, 4, {}}};
    auto* interaction = ReplaceResidentAction(6, walker->mainStorage, walker, args);
    assert(!interaction->Interrupt(0) && interaction->Change(0));
    assert(GetResidentMainAction(walker)->type == 15);
    assert(ResolveLocationTargetActor(0xB0, walker->room, &walker->position) == -1);
    assert(CreateBirdRecord(&save.animals, 1, 1, -1, 1, -1, 6));
    assert(ResolveLocationTargetActor(0xB2, walker->room, &walker->position) == 57);

    // The closer goat wins even when the farther one occupies the first slot.
    assert(CreateSheepOrGoatRecord(&save.animals, 25, -1, 6));
    assert(CreateSheepOrGoatRecord(&save.animals, 26, -1, 6));
    save.rooms[49] = save.rooms[50] = walker->room;
    save.positions[49] = save.positions[50] = walker->position;
    save.positions[50].z += 1.0f;
    save.positions[49].z += 3.0f;
    args.target.id = ResolveLocationTargetActor(0xB0, walker->room, &walker->position);
    assert(args.target.id == 50);
    interaction = ReplaceResidentAction(6, walker->mainStorage, walker, args);
    assert(interaction->Interrupt(0) && interaction->Change(0));
    finishTurn(GetResidentMainAction(walker));
    auto* active = GetResidentMainAction(walker);
    assert(active->type == 8);
    for (int frame = 1; frame <= 700; ++frame) {
        assert(!active->Handle(0));
        assert(active->Interrupt(0) == (frame % 100 == 0));
        assert(active->Change(0) == (frame == 700));
    }
    assert(GetResidentMainAction(walker)->type == 14);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    SceneController scenes;
    AwlCreateEraseManager("test", 1);
    DayTimer day;
    gDayTimer = &day;
    Weather weather;
    RuntimeState state;
    SaveGame save;
    EventManager events;
    assert(LoadChapterEventArchives(&events, 0));
    ResidentSlots slots;
    ResourceArchive paths;
    gPathDataArchive = &paths;
    LoadPathDataArchive(&paths);
    AwlCreateRoomActors("test", 1);
    InitializeChapterResidents(roomActors, 0);
    FileBuffer memory;
    ResourceArchive chapter;
    gLoadQueue->Reset();
    assert(gFiles->Exists("mainchapter0.arc.clz", FileManager::Automatic));
    gLoadQueue->ReadCompressed("mainchapter0.arc.clz", &memory);
    gLoadQueue->Wait();
    assert(chapter.Open(memory.buffer));
    assert(gArchives->Mount(&chapter));
    LoadChapterMotionSlots();
    LoadCharacterDesignData();
    LoadCommonFaceAnimations();
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    CreateResidentActors(roomActors, 0);
    for (int i = 1; i <= 33; ++i) {
        auto* actor = roomActors->residents[i];
        auto id = RoomActors::ActorId(i);
        auto* record = SavedResident(&save, id);
        assert(actor && actor->id == id && actor->ActorId::id == ResolveEventActorId(id));
        auto* task = GetResidentTask(actor);
        assert(actor->type == 1 && actor->ScheduledTask::priority == 0xb000);
        assert(actor->object.Kind() == save.rooms[id] && actor->object.Position() == &actor->position);
        assert(actor->object.Heading() == &actor->direction && actor->position.x == save.positions[id].x);
        assert(actor->position.z == save.positions[id].z && slots.residents[id].active);
        assert(task->type == record->taskType && task->resident == actor);
        assert(task->Mode().resident == actor && GetResidentMainAction(actor)->resident == actor);
        assert(!actor->BeginUpdate(0) && !actor->Tick(0) && !actor->EndUpdate(0));
    }
    int overrides = 0;
    for (int i = 1; i <= 33; ++i) {
        auto* actor = roomActors->residents[i];
        auto* main = GetResidentMainAction(actor);
        if (main->type != 1) continue;
        ++overrides;
        auto* priority = GetResidentPriorityAction(actor);
        assert(main->Change(0x800));
        assert(priority->type == 16 && priority->resident == actor);
        assert(priority->Change(0x800) && priority->type == 16);
        assert(priority->Change(0) && priority->type == 0);
        assert(main->type == 1 && main->resident == actor);
    }
    assert(overrides > 0);

    // A tool order gives resident 7 an 11:00 delivery and a 22:00 bedtime.
    save.orderSelection.data.tools = 1;
    auto* actor = roomActors->residents[7];
    const auto* courier = SavedResident(&save, 7);
    auto update = [&](u32 flags) {
        assert(!actor->BeginUpdate(flags) && !actor->Tick(flags) && !actor->EndUpdate(flags));
    };

    TargetId query{};
    actor->GetTarget(&query);
    assert(query.kind == 53);

    // The courier stays asleep while visible.
    gClock->ticks = courier->sleepTransition.ticks;
    actor->flags[0].value = 1;
    update(0);
    assert(GetResidentTask(actor)->type == 1);
    actor->flags[0].value = 0;
    update(0);
    assert(GetResidentTask(actor)->type == 2 && GetResidentTask(actor)->Mode().type == 3);
    actor->GetTarget(&query);
    assert(query.kind == 16);
    assert(courier->dailySchedule == 7 && courier->scheduleStep == 0);
    assert(actor->room == 13 && courier->location == 39 && actor->location == 59);
    assert(courier->departure.Hour() == 5 && courier->departure.Minute() == 2);

    // Run the scheduled motion, then follow the route across the outdoor map.
    bool motion = false, detoured = false;
    int walking = 0;
    const Vec player = save.positions[0];
    for (int i = 0; i < 1200; ++i) {
        gClock->AddSeconds(1);
        update(0);
        if (!motion && GetResidentMainAction(actor)->type == 12) {
            motion = true;
            checkConversations(actor, events);
        }
        if (actor->room == 1) {
            if (GetResidentMainAction(actor)->type == 3) ++walking;
            // Interrupt a nearby-player detour and resume the original destination.
            if (GetResidentTask(actor)->type == 6) {
                assert(courier->location == 0x98 && courier->previousLocation == 59);
                assert(!detoured);
                detoured = true;
                state.field3F1 = false;
                save.positions[0] = player;
                update(0);
                assert(GetResidentTask(actor)->type == 6);
                FieldEvent resume(actor->ActorId::id, 26, ResolveEventActorId(8));
                assert(SendActorMessage(&resume) == 0);
                assert(courier->location == 59 && courier->previousLocation == 0);
            } else if (!detoured) {
                state.field3F1 = true;
                save.positions[0] = actor->position;
            }
            assert(GetResidentTask(actor)->type == 3 && actor->location == 59);
        }
        if (courier->scheduleStep == 1 && GetResidentTask(actor)->type == 2) break;
    }
    assert(detoured && motion && walking > 1 && actor->room == 10 && save.rooms[7] == 10);
    assert(GetResidentTask(actor)->type == 2 && courier->taskType == 2);
    assert(courier->location == 59 && actor->location == 165);
    assert(courier->departure.Hour() == 5 && courier->departure.Minute() == 30);

    // After Takakura's one-time greeting, empty hands and no previous gift lead to his spring line.
    const int previousMode = scenes.currentMode;
    scenes.currentMode = actor->room;
    assert(!save.player.item && !save.player.carried && !courier->previousItem);
    s32 bank = -1, line = -1;
    PrepareResidentDialogue(actor->id, 0);
    assert(SelectResidentConversation(actor->id, &bank, &line) == 73 * 6);
    assert(bank == 35 && line == 238 && save.eventFlags.greetings.Test(4));
    PrepareResidentDialogue(actor->id, 0);
    assert(SelectResidentConversation(actor->id, &bank, &line) == 140 * 6);
    assert(bank == 35 && line == 289);
    scenes.currentMode = previousMode;

    // A room-change event carries a placement by pointer.
    ActorRoomChange placement{actor->room, actor->position, {1, 0, 0}, 0};
    placement.position.x += 0.5f;
    FieldEvent move(actor->ActorId::id, ActorRoomChange::Kind, ResolveEventActorId(8), &placement);
    assert(SendActorMessage(&move) == 0);
    assert(actor->position.x == placement.position.x && save.positions[7].x == placement.position.x);
    assert(actor->direction.x == 1 && save.directions[7].x == 1);

    // Outdoors, crossing the farm boundary changes the answer without changing rooms.
    const auto indoors = placement;
    placement.room = 1;
    placement.position = {157.0f, 0.0f, 135.0f};
    assert(SendActorMessage(&move) == 0 && IsActorAtFarm(7));
    placement.position.x -= 0.5f;
    assert(SendActorMessage(&move) == 0 && !IsActorAtFarm(7));
    placement = indoors;
    assert(SendActorMessage(&move) == 0);

    // A room partner can request departure once during this visit.
    FieldEvent request(actor->ActorId::id, 26, ResolveEventActorId(8));
    assert(SendActorMessage(&request) == 0);
    assert(SendActorMessage(&request) == 3);

    // Resident 5 has no chapter 0 schedule and chooses from location list 9.
    auto* walker = roomActors->residents[5];
    const auto* unscheduled = SavedResident(&save, 5);
    gClock->ticks = unscheduled->sleepTransition.ticks;
    walker->flags[0].value = 0;
    assert(!walker->BeginUpdate(0) && !walker->Tick(0) && !walker->EndUpdate(0));
    assert(unscheduled->dailySchedule == residentSchedules[5].count && unscheduled->taskType == 2);
    const auto& choices = residentLocationLists[9];
    const auto* end = choices.locations + choices.count;
    assert(std::find(choices.locations, end, walker->location) != end);
    GameTime bedtime = *gClock;
    bedtime.AddHours(14);
    assert(unscheduled->sleepTransition.ticks == bedtime.ticks);

    checkAnimalInteraction(walker, save);
    checkFallback(walker, 1);
    checkFallback(walker, 30);
    // With no player in the room the pending dialogue yields to the departure action.
    auto* dialogue = GetResidentMainAction(walker);
    assert(!dialogue->Handle(0) && dialogue->Change(0));
    assert(GetResidentMainAction(walker)->type == 14);

    checkChildInteraction(roomActors->residents[1], save, state, events);
    // Nami's event sends her home for 23:00 and restores her map collision.
    auto* nami = roomActors->residents[4];
    ChangeResidentActivity(nami, 3);
    nami->object.enabled = false;
    SetResident4Bedtime(roomActors);
    const auto& namiBedtime = SavedResident(&save, 4)->sleepTransition;
    assert(namiBedtime.Hour() == 23 && namiBedtime.Minute() == 0);
    assert(nami->object.enabled && GetResidentTask(nami)->type == 3);
    gTasks->UpdateQueue::Clear();
    gTasks->DrawQueue::Clear();
    DestroyResidentActors(roomActors);
    assert(lowArenaAllocationCount == low && highArenaAllocationCount == high);
    const auto& delivery = save.orderSchedule.delivery;
    assert(delivery.Hour() == 11 && delivery.Minute() == 0);
    assert(courier->dailySchedule == 7 && courier->scheduleStep == 1);
    assert(courier->sleepTransition.Hour() == 22 && courier->sleepTransition.Minute() == 0);
    for (int slot = 1; slot <= 33; ++slot) {
        int id = RoomActors::ActorId(slot);
        assert(!roomActors->residents[slot] && !slots.residents[id].active);
        auto* saveData = SavedResident(&save, id);
        if (saveData->taskType != 1) continue;
        const auto& plan = residentSchedules[slot];
        assert(saveData->dailySchedule <= plan.count);
        GameTime end = saveData->scheduleStart;
        if (saveData->dailySchedule == plan.count) {
            end = *gClock;
            end.AddHours(14);
        } else {
            const auto& day = plan.days[saveData->dailySchedule];
            assert(day.count);
            end.AddMinutes(day.visits[day.count - 1].endMinute);
        }
        assert(saveData->sleepTransition.ticks == end.ticks);
    }
    AwlDestroyRoomActors();
    ReleaseCharacterDesignData();
    ReleaseSharedFaceAnimations();
    ReleaseAllMotionSlots();
    gArchives->Unmount(&chapter);
    chapter.Close();
    memory.Release();
    ClosePathDataArchive(&paths);
    gPathDataArchive = nullptr;
    gDayTimer = nullptr;
}
