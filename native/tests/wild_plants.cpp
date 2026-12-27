#include "disc.h"
#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/List.inl"
#include "game/LoadQueue.h"
#include "game/ObjectPool.h"
#include "game/Scene.h"
#include "game/WildPlant.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"

#include <iostream>
#include <stdexcept>

struct ItemMessage : FieldEvent {
    using FieldEvent::FieldEvent;
};

void InitializeGame();
struct OcclusionManager;
extern ObjectPool wildPlantPool;
extern ResourceArchive wildPlantArchive;
extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern u32 cameraVisibilityCell;
extern OcclusionManager* gOcclusionManager;
void BuildOcclusionFrustum(OcclusionManager*, f32, f32);
bool AreBoundsVisible(OcclusionManager*, const Bounds*);
bool AwlInOriginalFrustum(const Bounds*);
u32 CountFreeRingBufferSlots(RingBuffer*);
s32 SendActorMessage(ItemMessage*);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

struct Gatherer : PositionedActor {
    Gatherer() : PositionedActor(1, 1, 0) {}
    s32 sender{}, item{};
    s32 Receive(ItemMessage* event) override {
        check(event->kind == 29 && event->target == id, "Incorrect response to harvest request");
        sender = event->sender;
        item = event->item;
        return 0;
    }
};

void checkHarvest(WildPlant& plant) {
    Gatherer player;
    ItemMessage request(plant.id, 3, player.id);
    check(SendActorMessage(&request) == 0 && plant.state == 3 && player.sender == plant.id &&
              player.item == 1087, "Harvest did not offer the expected summer item");
    ItemMessage confirm(plant.id, 28, player.id);
    check(SendActorMessage(&confirm) == 1 && !plant.state && !plant.room && !plant.group &&
              plant.data->value == 4, "Confirmed harvest did not hide the plant for four days");
    for (int days = 3; days >= 0; --days) {
        plant.BeginUpdate(MidnightEvent);
        check(plant.data->value == days && plant.room == (days == 0),
              "Wild plant regrew on the wrong day");
    }
    gTasks->UpdateQueue::Clear();
}

void checkSeason(Task& task, u32 season) {
    constexpr u32 counts[] = {45, 41, 48, 30};
    gClock->Set(0, 0, season, 0, 0, 0, 0);
    task.BeginUpdate(MidnightEvent);
    auto& manager = *gWildPlantManager;
    WildPlant* summer = nullptr;
    u32 count = 0;
    for (auto* link = manager.head.next; link != &manager.tail; link = link->next) {
        auto* plant = link->value;
        check(plant->id == s32(count) + WildPlantManager::FirstId && plant->type == 2 &&
                  !plant->state && plant->room == 1 && plant->group >= 1 && plant->group <= 16 &&
                  plant->ScheduledTask::priority == 0x7000 && plant->data == &gSaveGame->savedFlags[count],
              "Incorrect wild plant identity, location, priority or save slot");
        check(plant->plantType >= 0 && plant->plantType < WildPlantManager::ModelCount &&
                  plant->model && plant->model == manager.models[plant->plantType] && plant->matrix &&
                  plant->position.x == plant->matrix[0][3] && plant->position.y == plant->matrix[1][3] &&
                  plant->position.z == plant->matrix[2][3], "Incorrect plant model or affine transform");
        TargetId target{};
        static_cast<ActorId*>(plant)->GetTarget(&target);
        check(plant->plantType == 15 ? target.kind == 24 && target.index == -1 :
                                       target.kind == 23 && target.index == 45,
              "Incorrect wild plant interaction target");
        if (plant->plantType == 12) summer = plant;
        plant->BeginUpdate(0);
        check(plant->UpdateTask::priority == 0x1000, "Plant did not register for visibility");
        ++count;
    }
    check(count == counts[season] && CountFreeRingBufferSlots(&wildPlantPool) == 48 - count,
          "Incorrect seasonal wild plant count or pool usage");
    const auto before = awl::gx::stats();
    gTasks->UpdateQueue::Update(0);
    gTasks->DrawQueue::Draw(0);
    const auto after = awl::gx::stats();
    check(after.displayLists == before.displayLists + 5 * count && after.unsupported == before.unsupported,
          "Wild plants did not submit their display lists");
    gTasks->UpdateQueue::Clear();
    gTasks->DrawQueue::Clear();
    if (season == 1) {
        check(summer, "Summer did not include the four-day plant");
        checkHarvest(*summer);
    }
}

void checkScene(bool mounted) {
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    auto* task = AwlCreateWildPlantManager("wild_plants", 1);
    auto* manager = gWildPlantManager;
    check(manager && task == static_cast<Task*>(manager) && manager->resource &&
              manager->resource->Count() == 16 && manager->resource->texture &&
              wildPlantPool.stride == sizeof(WildPlant) && wildPlantPool.capacity == 48,
          "Incorrect native plant manager, display resource or actor pool");
    check(gArchives->Contains(manager->resource->palette) == mounted &&
              gArchives->Contains(wildPlantArchive.owned) == mounted,
          "Plant assets came from the wrong source");
    gTasks->Register(task, 0xd000);
    gSaveGame->savedFlags[0].value = 2;
    manager->Populate(0);
    auto* dormant = manager->head.next->value;
    check(dormant && !dormant->room && !dormant->group, "Dormant plant spawned before regrowth");
    gSaveGame->savedFlags[0].value = -1;
    dormant->BeginUpdate(ScenePairEvent);
    check(dormant->room == 1 && dormant->group, "A negative counter did not restore its plant");
    gTasks->UpdateQueue::Clear();
    gSaveGame->savedFlags[0].value = 0;
    for (u32 season = 0; season < 4; ++season) checkSeason(*task, season);
    AwlDestroyWildPlantManager();
    check(!gWildPlantManager && lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Wild plant shutdown leaked a manager or game allocation");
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
    AwlCreateOcclusionManager("wild_plants", 1);
    // Frame the entire valley without filtering by an individual visibility cell.
    cameraVisibilityCell = u32(-1);
    BuildOcclusionFrustum(gOcclusionManager, 45.0f, 4.0f / 3.0f);
    Mtx view;
    PSMTXIdentity(view);
    view[0][3] = -100.0f;
    view[2][3] = -640.0f;
    gCamera->SetView(view);
    // A plant just beyond the old right edge should draw in widescreen.
    // Visibility checks for leaf spawns and wildlife still use the old edge.
    const Bounds edge(499, 0, -1, 501, 2, 1);
    check(!AreBoundsVisible(gOcclusionManager, &edge), "Original camera drew outside the frustum");
    awl::gx::setAspect(awl::gx::Aspect::Wide);
    check(AreBoundsVisible(gOcclusionManager, &edge) && !AwlInOriginalFrustum(&edge),
          "Widening the draw area changed the simulation frustum");
    awl::gx::setAspect(awl::gx::Aspect::Original);
    SaveGame save;
    checkScene(false);
    FileBuffer common;
    common.useBlock = 1;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("commonall.arc.clz", &common), "Cannot load common assets");
    gLoadQueue->Wait();
    ResourceArchive archive;
    check(common.decoded && archive.Open(common.buffer) && gArchives->Mount(&archive),
          "Cannot mount common assets");
    checkScene(true);
    gArchives->Unmount(&archive);
} catch (const std::exception& error) {
    std::cerr << "Wild plant test failed. " << error.what() << '\n';
    return 1;
}
