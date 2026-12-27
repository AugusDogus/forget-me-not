#include "disc.h"
#include "game/Camera.h"
#include "game/EventInterpreter.h"
#include "game/FieldView.h"
#include "game/FishRecord.h"
#include "game/FishingManager.h"
#include "game/Frame.h"
#include "game/LoadQueue.h"
#include "game/MapResources.h"
#include "game/MapWorld.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/world.h"

#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
void LoadItemModelResources();
const OrbitView* GetEventFishingActor(const FishingData*);
void EnableFishingManager(FishingManager*);
void DisableFishingManager(FishingManager*);
void LoadFishingCatchModel(FishingTask*, u32);
void HideFishingActor(FishingManager*);
s32 TryStartFishingCast(FishingManager*);
bool TryBeginFishingReel(FishingManager*);
void SetFishingCatchView(FishingManager*);
s32 GetFishingCatchItem(FishingManager*);
void AdjustFishingCameraYaw(FocusView*, f32);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void frame() {
    gTasks->BeginUpdate(0);
    gTasks->Update(0);
    gTasks->EndUpdate(0);
    gTasks->UpdateQueue::Update(0);
    gTasks->UpdateQueue::Clear();
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    AdvanceFrame();
}

void cast(FishingManager* manager) {
    EnableFishingManager(manager);
    auto* fish = manager->fish;
    check(AwlFishingManagerEnabled() && fish && fish->state == 0 && !fish->mode &&
              fish->ScheduledTask::priority == 0x9000 && fish->model && fish->room == 1 &&
              fish->position.x == 71 && fish->position.z == 108,
          "Bobber did not spawn at the player");
    check(TryStartFishingCast(manager) && !TryStartFishingCast(manager) && manager->view &&
              manager->view == gFocusView && manager->cast.position.x == 76,
          "Cast did not start once at the expected target");
    AdjustFishingCameraYaw(manager->view, 35);
    check(manager->view->offset.y == 30, "Fishing camera exceeded its yaw limit");
    for (int i = 0; i < 24; ++i) frame();
    check(!fish->mode, "Bobber appeared before casting");
    const auto before = awl::gx::stats();
    frame();
    check(fish->state == 1 && fish->mode == 1 && fish->DrawTask::priority == 0x2003 &&
              awl::gx::stats().displayLists == before.displayLists + 4,
          "Bobber did not draw on frame 25");
    for (int i = 0; i < 100 && manager->state != FishingCatch::Waiting; ++i) frame();
    check(manager->state == FishingCatch::Waiting && manager->cast.area == 2 &&
              fish->motion.onWater && fish->state == 2 && manager->cast.wait > 0 &&
              manager->cast.fishIndex == s32(fish->fishIndex),
          "Bobber did not settle in area 2 with a fish");
}

void checkCatch(FishingManager* manager) {
    cast(manager);
    auto* fish = manager->fish;
    bool drifted = false, nibbled = false, bit = false;
    for (int i = 0; i < 3000 && manager->cast.biteTimer != 30; ++i) {
        frame();
        drifted |= fish->state == 3;
        nibbled |= fish->state == 4;
        bit |= fish->state == 5;
    }
    check(drifted && nibbled && bit && manager->cast.biteTimer == 30,
          "Fishing did not progress from drifting through a nibble and bite");
    check(TryBeginFishingReel(manager) && manager->state == FishingCatch::Reeling &&
              fish->state == 6 && fish->mode == 3 && manager->view->mode == 1,
          "Reeling at peak bite time missed the fish");
    const int frames = manager->cast.reelTimer;
    check(frames == GetFishReelFrames(manager, manager->cast.fishIndex) && frames > 0,
          "Incorrect reeling duration");
    for (int i = 0; i < frames; ++i) frame();
    check(manager->state == FishingCatch::Done && fish->state == 7 && fish->mode == 2 &&
              !fish->motion.onWater && GetFishingCatchItem(manager) == GetFishRecord(fish->fishIndex)->item,
          "Reeling did not return the selected catch");
    for (int i = 0; i < 48; ++i) frame();
    check(fish->cast.landed, "Caught fish never landed");
    SetFishingCatchView(manager);
    check(manager->view->mode == 2, "Camera did not switch to the catch view");
    HideFishingActor(manager);
    check(fish->state == 9 && !fish->mode, "Fishing actor did not hide");
}

void checkModels(FishingTask* fish) {
    for (u32 index = 0; index < 16; ++index) {
        LoadFishingCatchModel(fish, index);
        auto& slot = fish->actor;
        check(fish->fishIndex == index && fish->modelIndex == index / 2 && slot.active &&
                  slot.resources.model && slot.resources.base && slot.resources.geometry &&
                  slot.resources.skeleton && slot.playback.current, "Fish model incomplete");
        slot.Advance();
        fish->mode = 2;
        const auto before = awl::gx::stats();
        fish->Draw(0);
        check(awl::gx::stats().displayLists == before.displayLists + 5,
              "Fish model submitted the wrong number of display lists");
    }
}

void checkScene() {
    Vec water{76, 0, 108};
    water.y = gMapWorld->WaterHeight(&water);
    check(gMapWorld->CanFish(&water) && gMapWorld->FishingArea(&water) == 2, "Missing fishing area 2");
    gSaveGame->player.item = 0x4f3;
    gSaveGame->positions[0] = Vec{water.x - 5, water.y + 0.5f, water.z};
    gSaveGame->directions[0] = Vec{1, 0, 0};

    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    const auto unsupported = awl::gx::stats().unsupported;
    auto* manager = static_cast<FishingManager*>(AwlCreateFishingManager());
    check(manager && gFishingManager == manager && !AwlFishingManagerEnabled(),
          "Fishing manager did not initialize");
    gTasks->Register(manager, 0xd000);
    checkCatch(manager);
    checkModels(manager->fish);

    cast(manager);
    check(!TryBeginFishingReel(manager) && manager->state == FishingCatch::Idle &&
              manager->fish->state == 8 && !manager->fish->motion.onWater,
          "Reeling before a bite did not return the empty bobber");
    for (int i = 0; i < 48; ++i) frame();
    check(manager->fish->cast.landed, "Empty bobber never landed");
    DisableFishingManager(manager);
    check(!manager->fish && !manager->view && !AwlFishingManagerEnabled(), "Fishing still active");
    delete manager;
    check(awl::gx::stats().unsupported == unsupported, "Fishing issued an unsupported GX command");
    check(!gFishingManager && lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Fishing leaked a manager or game allocation");
}

void checkEventCamera(FishingData& data) {
    FieldView field;
    data.actor = AwlCreateFishingView();
    const auto* camera = GetEventFishingActor(&data);
    check(camera && camera->settings.distance == field.settings.distance &&
              camera->settings.nearPlane > 0, "Event camera did not use the room preset");
    RemoveFishingSessionActor(&data);
    check(!data.actor, "Room camera survived fishing session removal");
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
    scenes.currentMode = 1;
    SaveGame save;
    Scene scene(4);
    scenes.current = &scene;
    Mtx view;
    PSMTXIdentity(view);
    gCamera->SetView(view);
    FileBuffer common;
    common.useBlock = 1;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("commonall.arc.clz", &common), "Cannot load common assets");
    gLoadQueue->Wait();
    ResourceArchive archive;
    check(common.decoded && archive.Open(common.buffer) && gArchives->Mount(&archive),
          "Cannot mount common assets");
    LoadItemModelResources();
    gMapResources->Open("fishing.col", 8);
    check(gMapResources->Loaded(8), "Fishing collision missing");
    AwlCreateOcclusionManager("fishing", 1);
    RuntimeState runtime;
    AwlCreateEraseManager("fishing", 1);
    EventManager events;
    checkEventCamera(runtime.resource);
    auto* effects = AwlCreateWorldEffects();
    checkScene();
    AwlDestroyWorldEffects(effects);
    gMapWorld->Release();
    gArchives->Unmount(&archive);
} catch (const std::exception& error) {
    std::cerr << "Fishing test failed. " << error.what() << '\n';
    return 1;
}
