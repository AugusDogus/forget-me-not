#include "disc.h"
#include "game/DayTimer.h"
#include "game/EventInterpreter.h"
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/FieldView.h"
#include "game/FileUpdater.h"
#include "game/FishingManager.h"
#include "game/FishRecord.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/PlayerActor.h"
#include "game/PlayerCommands.h"
#include "game/Preload.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/ScreenProjection.h"
#include "game/Shortcut.h"
#include "game/TargetEvent.h"
#include "game/Weather.h"
#include "game/WildPlant.h"
#include "game/Wind.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/os.h"
#include "sdk/world.h"

#include <iostream>
#include <stdexcept>
#include <string>

struct ItemMessage : FieldEvent {
    using FieldEvent::FieldEvent;
};

void InitializeGame();
struct Livestock;
extern "C" {
Livestock* CreateCowRecord(AnimalData*, s32, s32, s32);
void LoadCommonFaceAnimations();
void LoadChapterCharacterModel(s32);
void LoadMotionSlot(s32, u8);
s32 GetChapterMotionBank(s32);
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern awl::PadState padCopyStatus[4];
s32 BeginPlayerActorUpdate(PlayerActor*, u32);
s32 EndPlayerActorUpdate(PlayerActor*, u32);
s32 TickPlayerActor(PlayerActor*, u32);
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
void AwlCreateRoomActors(const char*, s32);
void AwlDestroyRoomActors();
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
const MotionStep* SelectHorseActionMotion(ActionState*, s32, u8);
s32 ReceivePlayerActorMessage(PlayerActor*, FieldEvent*);
s32 ChangePlayerState(PlayerActor*, s32);
void RefreshPlayerHeldItemModel(PlayerActor*);
bool IsDialogueWindowActive();
void CancelScreenFade(ScreenFade*);
void BeginReportSession(ReportRecord*);
void FinishReportSession(ReportRecord*);
void SetAlarmTime(CalendarState*, u8, u8);
void SetAlarmEnabled(CalendarState*, u8);
u8 IsAlarmEnabled(const CalendarState*);
void SchedulePlayerSleep(PlayerStatus*);
void HandlePlayerDismountCommand(PlayerActor*, StateEvent*);
void SetReportResult(ReportRecord*, s32);
u8 HasPlayerReachedAwakeLimit(const PlayerStatus*);
u8 CheckPlayerSleepinessWarning(PlayerStatus*);
bool IsPlayerStaminaCritical(const PlayerStatus*);
void ReleaseChapterCharacterModel(s32);
void ReleaseMotionSlot(s32);
void ReleaseSharedFaceAnimations();
void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 room);
void ReleaseWorldMapResources();
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// A field actor records the command protocol independently of the animal and crop state machines.
struct Target : PositionedActor {
    Target(const PlayerActor& player, TargetId target, s32 id = 2) : PositionedActor(id, 0, 0), info(target) {
        Vec point = player.position;
        point.z += 1.0f;
        SetActorLocation(this, player.room, &point);
        cosine = -1.0f;
        direction = axisNorth;
        rangeSquared = 9.0f;
    }

    TargetId info;
    s32 message{}, item{}, reply{1};
    uaddr data{};
    PlayerCommands::Placement pose{};

    void GetTarget(TargetId* target) override { *target = info; }

    s32 Receive(ItemMessage* event) override {
        message = event->kind;
        item = event->item;
        data = event->data;
        if (message == 0x10) pose = *reinterpret_cast<const PlayerCommands::Placement*>(data);
        return reply;
    }
};

void frame(PlayerActor& player, u32 pressed = 0, u32 events = 0) {
    AdvanceFrame();
    player.display->Advance();
    padCopyStatus[0].pressed = pressed;
    BeginPlayerActorUpdate(&player, events);
    TickPlayerActor(&player, events);
    EndPlayerActorUpdate(&player, events);
    gTasks->UpdateQueue::Clear();
    padCopyStatus[0].pressed = 0;
}

int finishAction(PlayerActor& player, int limit = 180) {
    const auto state = player.state;
    for (int i = 1; i <= limit; ++i) {
        frame(player);
        if (player.state != state) return i;
    }
    throw std::runtime_error("Player state " + std::to_string(state) + " did not finish within " +
                             std::to_string(limit) + " frames");
}

void requestMovement(PlayerActor& player) {
    FieldEvent request(player.id, 0x31, 0x13f);
    request.data = 1;
    check(ReceivePlayerActorMessage(&player, &request) == 0 && player.state == 1,
          "Player did not accept a movement state request");
}

void checkMotions(PlayerActor& player) {
    const auto motion = [&player](s32 action, s32 kind, s32 item, s32 carried) {
        return SelectPlayerActionMotion(&player.animation, action, kind, item, carried, 4, 0);
    };
    check(motion(2, 53, 0, 0) == playerMotionSequences[motionActionTables.basic[2][0]] &&
              motion(3, 53, 0x4de, 0) == playerMotionSequences[motionActionTables.basic[3][3]] &&
              motion(18, 53, 0, 2) == playerMotionSequences[motionActionTables.carry[0][3]] &&
              motion(40, 1, 0, 2) == playerMotionSequences[motionActionTables.tool[5][10]] &&
              motion(34, 20, 0, 0) == playerMotionSequences[270],
          "Player motion selection used the wrong action row or held-item column");
    check(SelectHorseActionMotion(&player.animation, 24, 0) == horseMotionSequences[34] &&
              SelectHorseActionMotion(&player.animation, 24, 0xff) == horseMotionSequences[35],
          "Horse motion selection used the wrong alternate column");
    s32 group = -1, rate = -1;
    ClassifyPlayerActionSkill(player.status, &group, &rate, nullptr, 27, 1087, 23, 1);
    check(group == 0 && rate == 0, "Gathering a wild plant should not award a skill rate");
}

void checkTools(PlayerActor& player) {
    constexpr s32 wateringCan = 0x4ec;
    frame(player, awl::PadX, 0x800);
    check(player.state == 1 && !player.task, "Disabled controls opened the shortcut menu");
    frame(player, awl::PadX);
    check(player.state == 3 && player.task && !gClock->running, "X did not open the shortcut menu");
    auto* menu = static_cast<Shortcut*>(player.task);
    check(menu->active && menu->items[0].item == NoItem, "Empty shortcut page had a selection");
    frame(player, awl::PadA);
    check(player.task == menu && player.state == 3, "A accepted an empty item slot");
    frame(player, awl::PadB);
    check(player.state == 1 && !player.task && gClock->running, "B did not dismiss the shortcut menu");

    check(player.rucksack->ChangeAt(wateringCan, 1, -1, 0, 0), "Could not add a watering can");
    frame(player, awl::PadX);
    check(player.state == 3 && player.task && static_cast<Shortcut*>(player.task)->items[0].item == wateringCan,
          "Shortcut menu selected the wrong item");
    frame(player, awl::PadA);
    check(player.state == 8 && !player.task && gClock->running && player.status->item == wateringCan &&
              !player.rucksack->HasItem(wateringCan) && player.display->playback.object == player.primary,
          "A did not move the watering can from the rucksack into the player's hands");
    finishAction(player);
    check(player.state == 1, "Equipping a tool did not restore movement");

    Target field(player, {19, 19});
    gSaveGame->counts[0] = 2;
    field.reply = 0;
    frame(player, awl::PadA);
    check(player.state == 121 && player.overlay.slots[0] == PlayerCommands::Use && field.message == 1 &&
              field.item == wateringCan && field.data == 1 && gSaveGame->counts[0] == 1 &&
              player.status->wateringCanUses[0].value == 1 && player.display->playback.object == player.secondary,
          "Watering did not send the tool or consume one charge");
    check(finishAction(player) == 60 && player.state == 0 && field.message == 28 &&
              player.display->playback.object == player.primary,
          "Watering did not confirm after 60 frames and restore the held item");
    requestMovement(player);
    gSaveGame->counts[0] = 0;
    field.reply = 1;
    frame(player, awl::PadA);
    check(player.state == 1 && field.message == 1 && !field.data && gSaveGame->counts[0] == 0,
          "A rejected empty watering can still used a charge or entered the action");
    frame(player, awl::PadB);
    check(player.state == 7, "B did not start stowing the held tool");
    finishAction(player);
    check(player.state == 1 && player.status->item == NoItem && player.rucksack->Quantity(wateringCan) == 1 &&
              !player.display->playback.object, "Stowing lost or duplicated the tool");
}

void checkTargets(PlayerActor& player) {
    Target animal(player, {1, 0});
    frame(player, awl::PadY);
    check(player.state == 1 && player.overlay.slots[0] == PlayerCommands::TalkAnimal &&
              player.overlay.slots[3] == PlayerCommands::Pet && animal.message == 19,
          "Y did not route the pet command to the nearby animal");
    player.status->carried = animal.id;
    ChangePlayerState(&player, 0xb0);
    frame(player, awl::PadB);
    check(player.state == 0xb0 && player.overlay.slots[1] == PlayerCommands::PutDown &&
              player.overlay.selection == 10 &&
              animal.message == 16 && animal.pose.room == player.room &&
              animal.pose.position.z == player.position.z + 0.65f && animal.pose.heading.z == player.direction.z,
          "Held-child placement was not sent in front of the player");
    animal.reply = 0;
    frame(player, awl::PadB);
    check(player.state == 0xb9 && player.status->carried == animal.id,
          "An accepted B command did not start putting the child down");
    check(finishAction(player) == 20 && player.state == 0 && !player.status->carried && animal.message == 28,
          "Child placement did not finish after 20 frames");
    requestMovement(player);
    gRuntimeState->field3D8 = 1.0f;
    HandlePlayerDismountCommand(&player, nullptr);
    check(player.overlay.slots[0] == 0, "Moving horse offered a dismount");
    gRuntimeState->field3D8 = 0.0f;
    gRuntimeState->start = player.position;
    gRuntimeState->end = player.direction;
    HandlePlayerDismountCommand(&player, nullptr);
    check(player.overlay.slots[0] == PlayerCommands::Dismount && player.overlay.slots[2] == 102,
          "Stationary horse did not offer a dismount");
}

void checkHarvest(PlayerActor& player) {
    WildPlant plant(12, WildPlantManager::FirstId, &gSaveGame->savedFlags[0]);
    Vec point = player.position;
    point.z += 1.0f;
    SetActorLocation(&plant, player.room, &point);
    plant.cosine = -1.0f;
    plant.direction = axisNorth;
    player.direction.z = -1.0f;
    frame(player, awl::PadA);
    check(!plant.state && !player.overlay.slots[0], "Player harvested a plant behind him");
    player.direction = unitZ;
    frame(player, awl::PadA, 0x800);
    check(!plant.state && player.status->item == NoItem, "Disabled controls still harvested a plant");
    frame(player, awl::PadA);
    check(player.state == 123 && player.target == plant.id && player.targetId.kind == 23 &&
              player.overlay.slots[0] == 28 && plant.state == 3 && player.status->item == 1087,
          "A did not start the wild plant harvest");
    check(finishAction(player) == 19 && player.state == 124 && !plant.state && !plant.group &&
              plant.data->value == 4 && player.display->playback.object == player.primary,
          "Harvest did not attach the plant and set the four-day regrowth timer on frame 19");
    check(finishAction(player) == 19 && player.state == 0 && player.status->item == 1087,
          "Pickup follow-through did not return to idle with the harvested item");
}

void checkMovement(PlayerActor& player) {
    const Vec start = player.position;
    padCopyStatus[0].rawStickY = -72;
    for (int i = 0; i < 20 && player.state != 24; ++i) frame(player);
    padCopyStatus[0] = {};
    check(player.state == 24 && player.speed > 0.17f && player.position.z > start.z,
          "The player did not accelerate and jump at the farm fence");
    float peak = start.y;
    for (int i = 0; i < 30 && player.state == 24; ++i) {
        frame(player);
        if (player.position.y > peak) peak = player.position.y;
    }
    check(player.state == 0 && peak > start.y + 0.5f && player.position.z > start.z + 2.5f &&
              player.position.y == gMapWorld->GroundHeight(&player.position) &&
              gSaveGame->positions[0].z == player.position.z,
          "Jump did not land on terrain and persist the new player position");
    requestMovement(player);
    frame(player, awl::PadZ);
    check(player.state == 2 && gFieldView->saved, "Look mode did not save the field camera");
    padCopyStatus[0].rawStickY = 72;
    padCopyStatus[0].rawStickX = 32;
    for (int i = 0; i < 22; ++i) frame(player);
    padCopyStatus[0] = {};
    check(player.pitch == -1.5533430576324463f && player.yaw < 0.0f &&
              gFieldView->lookRotation.x == player.pitch, "Look mode did not clamp pitch at 89 degrees");
    frame(player, awl::PadB);
    check(player.state == 1 && !gFieldView->saved, "B did not restore the field camera");
}

void checkConditions(PlayerActor& player) {
    auto& status = *player.status;
    check(!HasPlayerReachedAwakeLimit(&status) && !CheckPlayerSleepinessWarning(&status) &&
              !IsPlayerStaminaCritical(&status), "Fresh player received a condition warning");
    status.stamina.Set(10000);
    status.staminaWarning20 = status.staminaWarning40 = 1;
    check(IsPlayerStaminaCritical(&status), "Ten percent stamina was not critical");
    requestMovement(player);
    frame(player);
    check(player.state == 0x25 && status.staminaResting, "Low stamina did not force a rest");
    const auto fullness = status.fullness.value;
    finishAction(player);
    check(player.state == 0 && !status.staminaResting && status.stamina.value >= 30000 &&
              !status.staminaWarning20 && !status.staminaWarning40 && status.fullness.value < fullness,
          "Recovery to 30 percent did not clear stamina warnings and return to idle");

    const u32 now = gClock->ticks;
    gClock->AddSeconds(79200);
    check(CheckPlayerSleepinessWarning(&status) && status.sleepinessWarning == 1,
          "Sleepiness warning did not fire after 22 hours awake");
    gClock->ticks = status.awakeLimit.ticks;
    check(HasPlayerReachedAwakeLimit(&status), "Awake deadline was not inclusive");
    gClock->ticks = now;

    auto& alarm = gSaveGame->calendar;
    gSaveGame->flag299AB = true;
    SetAlarmTime(&alarm, 6, 30);
    SetAlarmEnabled(&alarm, 1);
    check(IsAlarmEnabled(&alarm) && alarm.hour == 6 && alarm.minute == 30, "Alarm settings were not saved");
    gClock->Set(0, 0, 0, 0, 23, 0, 0);
    SchedulePlayerSleep(&status);
    check(status.sleepTime.ticks == gClock->ticks && status.wakeTime.Day() == 1 &&
              status.wakeTime.Hour() == 6 && status.wakeTime.Minute() == 30 && status.dreamFrames == 225,
          "Timed rest did not schedule the next morning alarm");
    gClock->ticks = now;
}

void dismissDialogue() {
    for (int i = 0; i < 150 && IsDialogueWindowActive(); ++i) {
        padCopyStatus[0].pressed = i % 5 == 0 ? awl::PadA : 0;
        gTasks->BeginUpdate(0);
        gTasks->UpdateQueue::Update(0);
        gTasks->UpdateQueue::Clear();
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    padCopyStatus[0] = {};
    check(!IsDialogueWindowActive(), "The dialogue did not close after pressing A");
}

// Exercise the bound virtual entries even in optimized builds.
[[gnu::noinline]] void checkLivestockBell(PlayerActor& player, FieldActor80& bell) {
    check(CreateCowRecord(&gSaveGame->animals, 1, -1, 6), "Could not add a cow to the barn");
    ItemMessage ring(bell.id, 10, player.id), confirm(bell.id, 28, player.id);
    check(bell.Receive(&ring) == 0 && bell.Receive(&confirm) == 0 && IsDialogueWindowActive(),
          "Ringing the livestock bell did not open the transfer prompt");
    dismissDialogue();
    bell.Tick(0);
    check(bell.state == 3 && gScreenEffects->fade.IsFading() &&
              player.display->playback.first == playerMotionSequences[124],
          "Accepting the livestock transfer did not play the bell motion during the fade");
    CancelScreenFade(&gScreenEffects->fade);
}

void checkReport(PlayerActor& player) {
    auto& report = gSaveGame->report;
    auto& finds = gSaveGame->digFindBox;
    check(finds.Change(1093, 1, -1), "Could not stage a stale digsite find");
    const auto held = player.status->item;
    BeginReportSession(&report);
    check(report.active && finds.Empty() && gRuntimeState->field4C == held && player.state == 0xd8 &&
              player.status->item == 0x4ff && player.display->playback.object == player.primary,
          "Digsite entry did not clear past finds, save the held item and equip the tool");
    frame(player);
    check(player.state == 0xd9, "The dig tool did not enter digsite idle");

    Target soil(player, {53, 0}, 0x4b5);
    frame(player);
    check(soil.message == 0x2d && player.overlay.slots[0] == 0x2f, "Dig command did not detect the soil");
    soil.reply = 0;
    frame(player, awl::PadA);
    check(player.state == 0xdb && soil.message == 0x18 && player.target == soil.id,
          "A did not send the dig action and start the motion");
    check(finishAction(player) == 92 && player.state == 0xdf && soil.message == 0x31,
          "Empty dig did not confirm the action");
    frame(player);
    check(player.state == 0xd9 && player.status->item == 0x4ff, "An empty dig did not restore idle");

    report.value = 1090;
    report.first = 209;
    frame(player, awl::PadA);
    check(player.state == 0xdb && soil.message == 0x18, "The second dig did not start");
    check(finishAction(player) == 92 && player.state == 0xdc && soil.message == 0x31 &&
              player.status->item == report.value,
          "The successful dig did not display the item");
    check(finishAction(player, 360) == 309 && player.state == 0xdd && !gClock->running &&
              IsDialogueWindowActive(), "The eight-step reveal did not open the dig result dialogue");
    dismissDialogue();
    frame(player);
    check(player.state == 0xde && gClock->running, "Dig result dialogue did not close");
    check(finishAction(player) == 51 && player.state == 0xd9 && player.status->item == 0x4ff &&
              finds.Quantity(1090) == 1,
          "The dig tool was not restored after storing the find");
    check(finds.Change(1090, 1, -1) && finds.Change(1098, 1, -1), "Could not stage a digsite find and tablet");
    FinishReportSession(&report);
    check(!report.active && player.status->item == held && report.hasTablet && report.findCount == 3 &&
              report.lastFind == 1098 && report.addedAll && player.rucksack->Quantity(1090) == 2 &&
              !player.rucksack->HasItem(1098), "Digsite exit did not restore the held item or transfer finds");
    SetReportResult(&report, 1);
    SetReportResult(&report, 2);
    check(report.result == 1 && report.locked && gSaveGame->eventFlags.story.Test(61) &&
              !gSaveGame->eventFlags.story.Test(63), "A locked digsite report was overwritten");
    SetReportResult(&report, 3);
    check(report.result == 3 && gSaveGame->eventFlags.story.Test(62),
          "A forced digsite exit did not override the locked report");
}

void checkFishing(PlayerActor& player) {
    constexpr s32 rod = 0x4f3;
    Vec shore{71.0f, 0.0f, 108.0f};
    shore.y = gMapWorld->GroundHeight(&shore);
    SetActorLocation(&player, 1, &shore);
    player.direction = {1, 0, 0};
    player.status->item = rod;
    RefreshPlayerHeldItemModel(&player);
    ChangePlayerState(&player, 0);
    auto& fishing = *gFishingManager;
    const auto step = [&player] {
        gTasks->BeginUpdate(0);
        gTasks->Update(0);
        gTasks->EndUpdate(0);
        gTasks->UpdateQueue::Update(0);
        gTasks->DrawQueue::Clear();
        frame(player);
    };
    const auto cast = [&] {
        requestMovement(player);
        frame(player, awl::PadA);
        check(player.state == 0xe2 && fishing.enabled && fishing.fish, "A did not prepare a cast above water");
        frame(player);
        check(player.state == 0xe3 && fishing.state == FishingCatch::Casting && fishing.view,
              "Cast did not launch the bobber");
        for (int i = 0; i < 180 && player.state == 0xe3; ++i) step();
        check(player.state == 0xe5 && fishing.state == FishingCatch::Waiting && fishing.cast.area == 2,
              "Player did not face the bobber and wait for a bite");
    };

    cast();
    frame(player, awl::PadA);
    check(player.state == 0xe6, "Reeling before a bite did not miss the fish");
    for (int i = 0; i < 180 && player.state == 0xe6; ++i) step();
    check(player.state == 0 && !fishing.enabled && !fishing.fish && !fishing.view && player.status->item == rod,
          "The missed cast did not return the rod to the player");
    cast();
    for (int i = 0; i < 3000 && fishing.cast.biteTimer != 30; ++i) step();
    check(fishing.cast.biteTimer == 30, "The fishing rod did not get a bite");
    const auto index = fishing.cast.fishIndex;
    check(index >= 0 && index < 16, "The hooked fish has no species record");
    const auto catchItem = GetFishRecord(index)->item;
    frame(player, awl::PadA);
    check(player.state == 0xe7 && fishing.state == FishingCatch::Reeling, "A did not hook the fish");
    for (int i = 0; i < 400 && player.state != 0xea; ++i) step();
    check(player.state == 0xea && player.status->item == catchItem && player.rucksack->Quantity(rod) == 1 &&
              (gSaveGame->flags & (1u << index)) && IsDialogueWindowActive(),
          "The catch did not return the rod to the bag or show the fish");
    dismissDialogue();
    frame(player);
    check(player.state == 0 && gClock->running && !fishing.enabled && !fishing.fish && !fishing.view,
          "Fishing did not return control or release the bobber and view");
}

void checkCommands() {
    PlayerActor player;
    check(player.state == 41, "Player did not start in scene entry");
    frame(player);
    check(player.state == 0 && player.overlay.slots[0] == 0 && player.overlay.slots[2] == 101,
          "Scene entry did not offer the empty-hand commands");
    requestMovement(player);
    checkMotions(player);
    checkTools(player);
    checkTargets(player);
    {
        FieldActor80 bell({177.25f, 0, 137.09f}, axisEast, 1.76f, 0.37f);
        checkLivestockBell(player, bell);
    }
    checkHarvest(player);
    checkMovement(player);
    checkReport(player);
    checkFishing(player);
    checkConditions(player);
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    SceneController scenes;
    Scene scene(4);
    scenes.current = &scene;
    AwlCreateOcclusionManager("player_commands", 1);
    FileUpdater updater;
    PreloadManager preloads;
    SelectFileUpdate(gFileUpdater, 0);
    updater.Start();
    for (int i = 0; i < 10000 && !IsFileUpdateDone(&updater); ++i) {
        gTasks->BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    check(IsFileUpdateDone(&updater), "Common files did not finish loading");
    updater.Finish();
    DayTimer day;
    gDayTimer = &day;
    Weather weather;
    Wind::Manager wind;
    SaveGame save;
    scenes.currentMode = 1;
    RuntimeState runtime;
    ScreenProjection projection;
    AwlCreateEraseManager("player_commands", 1);
    EventManager events;
    AwlCreateIconManager("player_commands", 2);
    ResidentSlots residents;
    AwlCreateRoomActors("player_commands", 3);
    LoadCommonFaceAnimations();
    LoadChapterCharacterModel(0);
    LoadMotionSlot(GetChapterMotionBank(0), 0);
    LoadWorldMapResources(0, 0, 0, 0);
    gMapWorld->LoadField();
    auto* effects = AwlCreateWorldEffects();
    auto* fishing = AwlCreateFishingManager();
    gTasks->Register(fishing, 0xd000);
    FieldView view;
    save.rooms[0] = 1;
    save.positions[0] = {191.0f, 0.0f, 149.0f};
    save.positions[0].y = gMapWorld->GroundHeight(&save.positions[0]);
    save.directions[0] = unitZ;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkCommands();
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Player actions leaked game arena allocations");
    delete fishing;
    AwlDestroyWorldEffects(effects);
    gMapWorld->Release();
    ReleaseWorldMapResources();
    ReleaseMotionSlot(GetChapterMotionBank(0));
    ReleaseChapterCharacterModel(0);
    ReleaseSharedFaceAnimations();
    AwlDestroyRoomActors();
    AwlDestroyIconManager();
    gDayTimer = nullptr;
} catch (const std::exception& error) {
    std::cerr << "Player command test failed. " << error.what() << '\n';
    return 1;
}
