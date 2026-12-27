#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/ItemGroups.h"
#include "game/List.inl"
#include "game/Memory.h"
#include "game/ResidentSlots.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#include "game/RoomPiece.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/SoundPlayback.h"
#include "sdk/modules.h"
#include "wlp2/HybridPlant.h"

#include <cassert>
#include <dlfcn.h>

extern "C" s32 ResolveRoomVariant(s32 room);
extern "C" RoomPiece* CreateRoomObject(RoomPieces*, s32);
extern "C" RoomPiece* FindRoomObjectById(RoomPieces*, s32);
extern "C" MapSoundListener* gMapSoundListener;
extern "C" s32 SendActorMessage(FieldEvent*);
extern "C" s32 doorMessage, doorMessageDetail;
extern "C" s32 GetCurrentBroadcastSlot();
extern "C" void MarkCurrentBroadcastWatched(BroadcastSchedule*, bool);
extern "C" void AdvanceWatchedBroadcastEpisodes(BroadcastSchedule*);
extern "C" s16 GetCurrentBroadcastProgram(const BroadcastSchedule*);

static void checkBroadcasts(GameClock& clock, BroadcastSchedule& schedule) {
    const int days[] = {1, 0, 9};
    const int hours[] = {5, 12, 23};
    for (int slot = 0; slot < 9; ++slot) {
        clock.Set(0, 0, 0, days[slot / 3], hours[slot % 3], 0, 0);
        assert(GetCurrentBroadcastSlot() == slot);
        assert(!schedule.history.seen[slot]);
        MarkCurrentBroadcastWatched(&schedule, true);
        assert(schedule.history.seen[slot]);
        assert(GetCurrentBroadcastProgram(&schedule) ==
               (slot % 3 == 2 ? schedule.current.mode : schedule.current.program));
    }
    // The console copies nine big-endian halfwords from a table of words.
    AdvanceWatchedBroadcastEpisodes(&schedule);
    for (int slot = 0; slot < 9; ++slot) {
        assert(schedule.limits[slot] == (slot % 2 == 0 ? 0 : 10));
        assert(schedule.history.episode[slot] == slot % 2);
    }
}

static void checkHomeExit(SaveGame& save) {
    ItemGroups groups;
    SceneController scene;
    ScreenEffectTask effects;
    MapSoundListener listener{};
    gMapSoundListener = &listener;
    scene.currentScene = 6;
    scene.currentMode = save.rooms[0] = 3;
    {
        // Entry 13 sets a specific message and speaker when carrying actor 2.
        const MapChangePoint entrance(13);
        Vec position = entrance.record->position;
        DoorActor door(entrance.ObjectId(), &position, &entrance.record->direction, entrance.index);
        save.player.carried = 2;
        FieldEvent check(door.id, 10, 1);
        assert(SendActorMessage(&check) == 0 && door.state == 1);
        assert(doorMessage == 188 && doorMessageDetail == 1);
        save.player.carried = 0;
    }
    const MapChangePoint home(0), exit(home.record->link);
    Vec position = home.record->position;
    DoorActor door(exit.ObjectId(), &position, &home.record->direction, exit.index);
    FieldEvent open(door.id, 11, 1), ready(door.id, 28, 1);
    assert(SendActorMessage(&open) == 0 && door.state == 3);
    assert(SendActorMessage(&ready) == 0 && door.state == 4 && effects.fade.IsFading());
    SetFrameInterval(2);
    for (int i = 0; i < 25; ++i) {
        assert(scene.nextScene == -1 && save.rooms[0] == 3);
        AdvanceFrame();
        effects.fade.BeginUpdate(0);
        door.BeginUpdate(0);
        gTasks->DrawQueue::Clear();
    }
    assert(!effects.fade.IsFading() && scene.nextScene == 4 && scene.nextMode == 1);
    assert(save.rooms[0] == 1 && save.positions[0].x == 168 && save.positions[0].z == 121);
    assert(save.directions[0].z == 1 && listener.room == 1);
    gMapSoundListener = nullptr;
}

static void checkRoomPieces(TaskManager& tasks) {
    const auto* previous = tasks.Scheduler::head.next;
    {
        RoomPieces pieces;
        assert(gRoomObjects == &pieces);
        auto* piece = CreateRoomObject(&pieces, 0x8f);
        assert(FindRoomObjectById(&pieces, 0x8f) == piece && piece->ScheduledTask::priority == 0xa000);
        assert(!FindRoomObjectById(&pieces, 0x90) && !piece->flags.Test(RoomPiece::Visible));
        Mtx parent;
        PSMTXIdentity(parent);
        parent[0][3] = 3;
        piece->parent = parent;
        piece->velocity.x = 2;
        piece->flags[RoomPiece::Visible].Set();
        piece->flags[RoomPiece::ApplyAlpha].Set();
        assert(piece->BeginUpdate(0) == 0 && piece->DrawTask::priority == 0x8004);
        assert(piece->matrix[0][3] == 5);
    }
    assert(!gRoomObjects && tasks.Scheduler::head.next == previous);
    assert(tasks.DrawQueue::head.next == &tasks.DrawQueue::tail);
}

static void checkHybridPlant() {
    SceneModule room("wlp2.rel");
    assert(OSLink(&room, nullptr));
    auto create = reinterpret_cast<decltype(&AwlCreateRoomActor39)>(
        dlsym(room.handle, "AwlCreateRoomActor39"));
    assert(create);
    ItemGroups groups;
    SceneController scene;
    ScreenEffectTask effects;
    ResidentSlots slots;
    auto& actor = slots.residents[38];
    actor.face.character = 38;
    // The room borrows an already playing character from the resident manager.
    actor.playback.SetSequence(hiActorMotionSequences[0]);
    gClock->running = true;
    Task* plant = create();
    assert(plant && !gClock->running && groups.root.all.head.next->value->id == 39);
    auto* hybrid = static_cast<Hybrid::Plant*>(plant);
    assert(hybrid->character == &actor && hybrid->state == 0);
    plant->Tick(0);
    assert(hybrid->state == 1 && hybrid->step == 0);
    plant->BeginUpdate(0);
    assert(plant->UpdateTask::priority == 0x1010);
    plant->Tick(0);
    assert(hybrid->step == 1 && actor.playback.first == hiActorMotionSequences[0]);
    gTasks->UpdateQueue::Clear();
    delete plant;
    assert(groups.root.all.head.next == &groups.root.all.tail);
    assert(OSUnlink(&room));
}

static void checkDigSite(SaveGame& save) {
    SceneModule room("wlp2.rel");
    assert(OSLink(&room, nullptr));
    auto create = reinterpret_cast<decltype(&AwlCreateRoomChapterTask)>(
        dlsym(room.handle, "AwlCreateRoomChapterTask"));
    auto clear = reinterpret_cast<decltype(&AwlClearRoomChapterTask)>(
        dlsym(room.handle, "AwlClearRoomChapterTask"));
    assert(create && clear);
    RoomPieces pieces;
    ItemGroups groups;
    Mtx transforms[12];
    for (int i = 0; i < 12; ++i) {
        PSMTXIdentity(transforms[i]);
        transforms[i][0][3] = i;
        CreateRoomObject(&pieces, 0x139 + i)->parent = transforms[i];
    }
    save.report.counts[1] = 1;
    auto* task = create(0);
    auto* first = groups.root.all.head.next->value;
    assert(first->id == 0x4b5 && first->type == 11 && groups.root.all.tail.prev->value->id == 0x4c0);
    TargetId target;
    first->GetTarget(&target);
    assert(target.kind == 18 && target.index == 17);
    assert(FindRoomObjectById(&pieces, 0x139)->index == 2);
    assert(FindRoomObjectById(&pieces, 0x13a)->index == 1);

    auto* resident = SavedResident(&save, 6);
    resident->taskType = 3;
    resident->location = 0xa2;
    save.rooms[6] = 40;
    save.report.active = 1;
    task->BeginUpdate(0);
    assert(!save.report.locked && task->DrawTask::priority == 0x8001);
    FieldEvent highlight(first->id, 45, 1), dig(first->id, 24, 1), finish(first->id, 49, 1);
    assert(SendActorMessage(&highlight) == 0 && SendActorMessage(&dig) == 0);
    // The first successful dig selects a find. The player stores it after the dialogue.
    assert(save.report.value == 1090 && save.report.first == 209 && save.report.fields[0]);
    assert(save.report.counts[0] == 1 && save.digFindBox.Empty());
    assert(SendActorMessage(&finish) == 0 && FindRoomObjectById(&pieces, 0x139)->index == 1);
    first->GetTarget(&target);
    assert(target.kind == 18 && target.index == 18);
    for (u32 i = 0; i < save.digFindBox.Capacity(); ++i) {
        assert(save.digFindBox.Change(1000 + i, 1, i));
    }
    FieldEvent full(first->id + 2, 24, 1);
    assert(SendActorMessage(&full) == 0 && save.report.counts[2] == 1);
    assert(save.report.value == 0 && save.report.first == 0 && save.report.total == 2);
    resident->location = 0;
    task->BeginUpdate(0);
    assert(save.report.locked && save.report.result == 2);
    save.rooms[6] = 1;
    task->BeginUpdate(0);
    assert(save.report.result == 3);
    clear(task);
    assert(groups.root.all.head.next == &groups.root.all.tail);
    delete task;
    assert(OSUnlink(&room));
}

int main() {
    alignas(32) static u8 arena[1024 * 1024]{};
    Memory::InitializeWithArena(arena, sizeof(arena), arena + sizeof(arena), sizeof(arena));
    GameClock clock;
    TaskManager tasks;
    checkRoomPieces(tasks);
    SaveGame save;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    checkHomeExit(save);
    checkHybridPlant();
    checkDigSite(save);
    checkBroadcasts(clock, save.broadcast);
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    save.flag299AD = true;
    save.facility1 = save.facility2 = save.flag299AE = false;
    assert(ResolveRoomVariant(3) == 3 && ResolveRoomVariant(40) == 40);
    assert(ResolveRoomVariant(7) == 7 && ResolveRoomVariant(10) == 10 && ResolveRoomVariant(13) == 13);
    save.facility2 = true;
    assert(ResolveRoomVariant(7) == 50 && ResolveRoomVariant(10) == 10);
    save.facility1 = save.flag299AE = true;
    assert(ResolveRoomVariant(10) == 51 && ResolveRoomVariant(13) == 52);

    clock.Set(1, 0, 0, 0, 5, 0, 0);
    assert(ResolveRoomVariant(3) == 45 && ResolveRoomVariant(40) == 77);
    save.flag299AD = false;
    save.spouse = 2;
    assert(ResolveRoomVariant(3) == 55 && ResolveRoomVariant(6) == 76);
    save.spouse = 3;
    assert(ResolveRoomVariant(3) == 53 && ResolveRoomVariant(6) == 74);
    clock.Set(5, 0, 0, 0, 5, 0, 0);
    save.spouse = 4;
    assert(ResolveRoomVariant(3) == 60 && ResolveRoomVariant(40) == 81);
    assert(ResolveRoomVariant(4) == 66 && ResolveRoomVariant(5) == 72);
}
