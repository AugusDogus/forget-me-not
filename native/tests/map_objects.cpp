#include "disc.h"
#include "game/ActorModel.h"
#include "game/AnimalRecord.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/FieldEvent.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/LoadQueue.h"
#include "game/MapCondition.h"
#include "game/MapObject.inl"
#include "game/MapObjects.h"
#include "game/MapResources.h"
#include "game/MapWorld.h"
#include "game/Preload.h"
#include "game/RareEffect.h"
#include "game/ResourceArchive.h"
#include "game/Room.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Weather.h"
#include "game/Wind.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/crop_field.h"
#include "sdk/dvd.h"
#include "sdk/grass.h"
#include "sdk/modules.h"
#include "sdk/mtx.h"
#include "sdk/os.h"

#include <cmath>
#include <iostream>
#include <stdexcept>

struct ItemMessage : FieldEvent {
    using FieldEvent::FieldEvent;
};

void InitializeGame();
struct MapMotion;
struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
extern u32 cameraVisibilityCell;
void SetOcclusionActive(OcclusionManager*, bool);
s32 QueueOcclusionLateUpdate(OcclusionManager*, u32);
s32 GetWorldVisibilityCell(const OcclusionManager*, const Vec&);
u8 FindLinkedMapObjectContact(MapWorld*, s32*, Vec*, Vec*, s32*, const Vec*, const Vec*);
s32 ProbeMapJumpSurface(MapWorld*, const Vec*, Vec*, f32, f32);
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern MapMotion* mapObjectMotion;
extern GplResource* mapObjectGpl;
extern GplInstance** mapObjectInstances;
extern void* mapObjectLodVariants;
extern FieldModel mapObjectModels[26];
void UpdateMapObjectMotions(MapMotion*);
s32 GetModelVariantId(void*, s32, s32);
TexturePalette* GetMapObjectPalette();
void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 room);
void ReleaseWorldMapResources();
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkFarmInteractions() {
    auto send = [](ActorId& actor, s32 kind, s32 item = 0) {
        ItemMessage message(actor.id, kind, 1);
        message.item = item;
        return actor.Receive(&message);
    };
    FieldActor<77> water;
    check(send(water, 1, 1265) == 0 && gSaveGame->counts[2] == 140 &&
              send(water, 28) == 1 && water.state == 0,
          "Water source did not refill and release the upgraded watering can");
    check(send(water, 1, 3) == 3 && water.state == 0,
          "Water source accepted an item without a water capacity");

    FieldActor<78> bowl;
    check(send(bowl, 2, 3) == 0 && gSaveGame->petFoodItem == 3 && gSaveGame->petFoodAvailable &&
              send(bowl, 28) == 1 && gRuntimeState->field3F4,
          "Pet bowl lost its food or failed to update the field model");
    check(send(bowl, 21) == 0 && send(bowl, 28) == 1 &&
              !gSaveGame->petFoodAvailable && !gRuntimeState->field3F4,
          "Pet bowl still contains food after it was eaten");

    FieldActor<79> calf;
    check(send(calf, 2) == 0 && gSaveGame->calfFeedPending && send(calf, 28) == 1 &&
              calf.state == 0, "Calf feed was not queued");
    FieldActor80 bell({177.25f, 0, 137.09f}, axisEast, 1.76f, 0.37f);
    check(bell.room == 1 && send(bell, 10) == 0 && bell.state == 1,
          "Livestock bell did not start its transfer request");
}

void checkSpinningCrop() {
    const Vec plot{171.5f, 3.0f, 132.0f};
    const Vec saved = gSaveGame->positions[0];
    gSaveGame->positions[0] = plot;
    ModelNode root{};
    ActorModel model{};
    model.count = 1;
    model.nodes = &root;
    RareEffect plant(nullptr, plot, 0);
    plant.Configure(0x36, 0, 4, 2);
    auto tick = [&] {
        plant.BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        plant.Apply(&model);
        check(root.correction, "The spinning crop did not rotate its model");
        return root.correction[0][2];
    };
    // The plant takes 30 updates to stop. Distance ignores player height.
    for (int i = 0; i < 32; ++i) tick();
    const auto stopped = tick();
    gSaveGame->positions[0] = {plot.x + 1.5f, 0, plot.z};
    check(std::abs(tick() - stopped) < 0.00001f, "A nearby player did not stop the spinning crop");
    gSaveGame->positions[0].x += 0.01f;
    check(std::abs(tick() - stopped) > 0.001f, "The crop did not resume spinning after the player left");
    gSaveGame->positions[0] = saved;
}

void checkMovement() {
    auto& world = *gMapWorld;
    world.LoadField();
    checkSpinningCrop();
    checkFarmInteractions();
    Vec point{72.37f, 0, 43.375f};
    check(world.GroundForRoom(1) == 10 && world.GroundForRoom(7) == 11 &&
              world.GroundForRoom(9) == 12 && world.OnGround(&point) &&
              world.GroundFlags(&point) == 0x2020,
          "Loaded terrain or surface flags differ from the field collision data");
    MapObject player;
    player.ConfigureDefault();
    player.kind = 1;
    player.position = point;
    player.heading = unitZ;
    Vec result;
    player.Move(&result, &point, &point);
    check(player.Contact() == 0 && result.x == point.x && result.z == point.z &&
              std::abs(result.y - 2.34896f) < 0.001f,
          "Player movement did not resolve to the interpolated ground height");
    Vec fence{177.5f, 3, 131}, forward{2, 1, 0}, oblique{2, 0, 2};
    check(ProbeMapJumpSurface(&world, &fence, &forward, 1, 0.3f) == 1 &&
              std::abs(forward.x - 1) < 0.001f && forward.y == 0 &&
              ProbeMapJumpSurface(&world, &fence, &oblique, 1, 0.3f) == 7,
          "Fence jump ignored the approach angle or surface flag");

    PositionedActor owner(49, 9, 0);
    owner.room = 1;
    owner.position = result;
    owner.direction = unitZ;
    AnimalBody body;
    body.pose = &owner;
    body.ConfigureBySlot(0);
    MapObjectBase& linked = body;
    linked.Attach();
    // Approach each of the six interaction regions of cow-atari.lwo.col.
    const Vec approaches[] = {{0.1f, 0, 1.8f}, {0.1f, 0, -1.3f}, {1, 0, 0.6f},
                              {1, 0, -0.5f}, {-1, 0, 0.6f}, {-1, 0, -0.5f}};
    for (s32 i = 0; i < 6; ++i) {
        Vec from, position, heading;
        PSVECAdd(&owner.position, &approaches[i], &from);
        Vec to = from;
        if (i < 2) to.z = owner.position.z + 0.3f * approaches[i].z;
        else to.x = owner.position.x + 0.3f * approaches[i].x;
        player.Move(&result, &from, &to);
        check((player.Contact() & MapWorld::LinkedContact) &&
                  (result.x != to.x || result.z != to.z),
              "Player movement passed through the livestock mesh");
        s32 target = -1, side = -1;
        check(FindLinkedMapObjectContact(&world, &target, &position, &heading, &side, &from, &to) &&
                  target == 49 && side == i && position.x == owner.position.x &&
                  position.z == owner.position.z && heading.z == 1,
              "Livestock contact returned the wrong owner or interaction side");
    }
    linked.Detach();
    world.Release();
}

void checkConditions(SaveGame& save) {
    gClock->Set(0, 0, 0, 0, 7, 0, 0);
    save.facility1 = save.facility2 = save.flag299A9 = save.flag299AE = true;
    gRuntimeState->field3F3 = true;
    check(ShouldDrawMapObstacle(171) && ShouldDrawMapObstacle(172) &&
              ShouldDrawMapObstacle(173) && ShouldDrawMapObstacle(283) &&
              !EvaluateMapObjectCondition(4) && MapResources::RoomVariant(7) == 50 &&
              MapResources::RoomVariant(10) == 51 && MapResources::RoomVariant(13) == 52,
          "Map obstacles and room variants did not reflect farm upgrades");
    save.facility1 = save.facility2 = save.flag299A9 = save.flag299AE = false;
    gRuntimeState->field3F3 = false;
    check(!ShouldDrawMapObstacle(171) && !ShouldDrawMapObstacle(172) &&
              !ShouldDrawMapObstacle(173) && !ShouldDrawMapObstacle(283) &&
              EvaluateMapObjectCondition(4) && MapResources::RoomVariant(7) == 7,
          "Map obstacles retained stale upgrade flags");
    save.calfAreaActive = true;
    save.calfFeedPending = false;
    check(EvaluateMapObjectCondition(5) && !EvaluateMapObjectCondition(6),
          "The calf area showed pending feed");
    save.calfFeedPending = true;
    save.petFoodAvailable = true;
    AwlFishingActive() = true;
    check(!EvaluateMapObjectCondition(5) && EvaluateMapObjectCondition(6) &&
              EvaluateMapObjectCondition(8) && EvaluateMapObjectCondition(9),
          "Calf, fishing or pet conditions ignored their active flags");

    save.childStats.flags.PackedArray::operator[](15).value = 1;
    save.eventFlags.completed.Set(0x160);
    check(MapCondition(0x20) && !MapCondition(0x1f) && MapCondition(4) && !MapCondition(0x2a),
          "Incorrect child or completed event map condition");
    save.eventFlags.active.Set(0x138);
    check(!MapCondition(4) && MapCondition(0x2a), "Active event did not switch room variants");
    auto& stall = save.barn.stalls[0];
    stall.mode = 0;
    stall.feed[1] = 1;
    stall.enabled = true;
    save.barn.stalls[2].enabled = false;
    check(MapCondition(0x2e) && !MapCondition(0x2f) && MapCondition(0x56) &&
              MapCondition(0x5c) && !MapCondition(0x5d),
          "Adjacent barn stall or feed display selected the wrong model");
    for (s32 amount : {0, 1, 8000, 8001, 16000, 16001}) {
        save.coopFeed.feed.value = amount;
        const u32 model = amount == 0 ? 0x82 : amount <= 8000 ? 0x85 : amount <= 16000 ? 0x84 : 0x83;
        for (u32 id = 0x82; id <= 0x85; ++id)
            check(MapCondition(id) == (id == model), "Incorrect coop feed pile level");
    }

    save.eventFlags.completed.Set(0x135);
    save.storage.head = 1;
    save.storage.tail = 0;
    check(MapCondition(0x7b) && !MapCondition(0x7e) && MapCondition(0x8b) &&
              MapCondition(0x8c), "Incorrect storage or empty shipment condition");
    save.statement.stock.quantities[Stock::Products - 1] = 1;
    save.statement.stock.quantities[Stock::Products + Stock::Crops - 1] = 1;
    check(!MapCondition(0x8b) && !MapCondition(0x8c), "Shipment models skipped the last stock slots");
    check(save.foodStock.Capacity() == 330 && save.foodStock.Change(6, 9, 329) &&
              MapCondition(0x92) && !MapCondition(0x93),
          "Inventory models skipped the last food slot");
    save.toolRack.ActivateItem(1246);
    check(save.foodStock.Change(6, 1, 329) && !MapCondition(0x92) && MapCondition(0x93) &&
              MapCondition(0xa6), "Tool rack or inventory model missed the quantity threshold");
}

void swingDoor(DoorActor& door, f32 angle) {
    struct Swing {
        f32 angle, duration;
        bool sound;
    } swing{angle, 1.0f, false};
    ItemMessage event(door.id, 46, 73, &swing);
    check(door.Receive(&event) == 0 && door.visitor == 73 && door.state == 5,
          "Door did not start the requested swing");
    for (int i = 0; i < 40 && door.state; ++i) {
        UpdateMapObjectMotions(mapObjectMotion);
        door.BeginUpdate(0);
        door.Tick(0);
        door.EndUpdate(0);
    }
    check(door.state == 0 && door.visitor == 73 && (door.angle == 0) == (angle == 0),
          "Door failed to finish moving or lost its visitor");
}

void checkActors(MapObjects& map, u32 chapter) {
    u32 count = 0;
    DoorActor* movable = nullptr;
    for (auto* it = map.doors.head.next; it != &map.doors.tail; it = it->next) {
        auto* door = static_cast<DoorActor*>(it->value);
        check(door->type == 6 && door->state == 0 && door->pointIndex >= 0 &&
                  door->pointIndex < 107 && door->ScheduledTask::priority == 0xd000,
              "Invalid door actor or missing scheduled update");
        const MapChangePoint point(door->pointIndex);
        check(door->id == point.ObjectId(), "Door has the wrong map change target");
        if (!movable && point.record->index >= 0 && point.record->index < 24) movable = door;
        ++count;
    }
    check(movable && count == (chapter == 0 ? 26u : 28u), "Missing map change doors");
    swingDoor(*movable, 1.5707964f);
    ItemMessage wrong(movable->id, 27, 74);
    check(movable->Receive(&wrong) == 3 && movable->visitor == 73,
          "A second visitor took over an occupied door");
    swingDoor(*movable, 0);
    ItemMessage release(movable->id, 27, 73);
    check(movable->Receive(&release) == 0 && movable->visitor == -1,
          "Closed door did not release its visitor");

    s32 id = 211;
    for (auto* it = map.triggers.head.next; it != &map.triggers.tail; it = it->next) {
        auto* trigger = static_cast<InteractionTask*>(it->value);
        TargetId target{};
        trigger->GetTarget(&target);
        check(trigger->type == 6 && trigger->state == 0 && trigger->id == id++ &&
                  trigger->room == 1 && trigger->ScheduledTask::priority == 0xd000 &&
                  target.kind == 50 && target.index == 49,
              "Incorrect interaction trigger location, identity or target");
        trigger->Tick(0);
    }
    check(id == 236, "Expected 25 map interaction triggers");
}

void checkPasture(const Vec& position) {
    Mtx view;
    PSMTXTrans(view, -position.x, -position.y, -position.z);
    auto previous = gCamera->View();
    gCamera->SetView(view);
    auto cell = GetWorldVisibilityCell(gOcclusionManager, position);
    check(cell >= 0, "Pasture is outside the field visibility map");
    for (bool active : {true, false}) {
        cameraVisibilityCell = u32(-1);
        SetOcclusionActive(gOcclusionManager, active);
        QueueOcclusionLateUpdate(gOcclusionManager, 0);
        gTasks->UpdateQueue::Update(0);
        gTasks->UpdateQueue::Clear();
        gTasks->DrawQueue::Clear();
        check(cameraVisibilityCell == (active ? u32(cell) : u32(-1)),
              "Occlusion did not follow the active camera into the pasture");
    }
    gCamera->Reset();
    gCamera->matrix = previous;

    gWind->SetSpeed(3);
    gWind->SetDirection(0);
    Mtx pose, grass, plant;
    PSMTXTrans(pose, position.x, position.y, position.z);
    UpdateWindEffects(gWind);
    ApplyGrassWindTransform(gWind, pose, grass);
    ApplyPlantWindTransform(gWind, pose, plant);
    check(grass[2][1] < 0 && grass[2][1] >= -0.3f && grass[2][3] == position.z &&
              plant[1][2] > 0 && plant[1][3] == position.y,
          "Wind failed to bend grass and plants at their original positions");
    const f32 start = grass[2][1];
    for (int i = 0; i < 30; ++i) UpdateWindEffects(gWind);
    ApplyGrassWindTransform(gWind, pose, grass);
    check(grass[2][1] != start, "Grass did not move in the wind");
    for (int i = 0; i < 30; ++i) UpdateWindEffects(gWind);
    ApplyGrassWindTransform(gWind, pose, grass);
    check(grass[2][1] == start, "Grass sway did not repeat after 60 frames");
}

void checkFields() {
    checkPasture(gFieldManager->patches[0].position);
    for (s32 i = 0; i < 572; ++i) {
        FieldMarker& patch = gFieldManager->patches[i];
        check(patch.id == 632 + i && patch.index == i && patch.type == 4 && patch.room == 2 &&
                  patch.Record() == &gSaveGame->grass[i] && patch.position.x == 181.5f + i / 22 &&
                  patch.position.z == 128.5f + i % 22, "Grass patch address or position is wrong");
    }
    for (s32 i = 0; i < CropField::Count; ++i) {
        CropTile& tile = gCropField->tiles[i];
        const s32 group = i < 35 ? 0 : i < 70 ? 1 : 2;
        TargetId target{};
        tile.GetTarget(&target);
        check(tile.id == 0x1a5 + i && tile.type == 3 && tile.room == 2 && tile.index == i &&
                  tile.plot == &gCropField->groups[group] && tile.plot->soil == 1 << group &&
                  &tile.plot->plots[tile.field75] == &tile && tile.Save() == &gSaveGame->crops[i] &&
                  tile.State() == 1 && tile.Save()->flags.Get(1) && !tile.collision.enabled &&
                  tile.ground.state == 0 && target.kind == 19 && target.index == 19,
              "Untilled plot has an incorrect group, save record or target");
    }
    gFieldManager->BeginUpdate(0x10);
    gFieldManager->Tick(0);
    gFieldManager->EndUpdate(0);
    gCropField->BeginUpdate(0x40);
    gCropField->Tick(0);
    gCropField->EndUpdate(0);
    check(gSaveGame->crops[209].water == 9000 && gCropField->tiles[209].ground.color == 3,
          "Rain did not refill and darken the last plot");
}

void checkPlanting() {
    auto& tile = gCropField->tiles[209];
    auto& record = *tile.Save();
    auto command = [&](s32 kind, s32 item = 0, uaddr data = 0) {
        ItemMessage event(tile.id, kind, 1);
        event.item = item;
        event.data = data;
        return tile.Receive(&event);
    };
    constexpr s32 hoe = 1246, water = 1260;
    check(command(1, hoe) == 0 && tile.action == 3 && tile.phase == 1 &&
              command(28) == 1 && tile.State() == 2 && tile.phase == 0 && tile.ground.state == 1,
          "Hoe action did not till the selected plot");
    check(command(1, FirstSeed) == 0 && tile.action == 4 && command(28) == 1 &&
              record.seed == FirstSeed && tile.State() == 3 && tile.ground.state == 2 &&
              tile.collision.enabled, "Planting did not update seed, soil and collision");
    record.water = 0;
    check(command(1, water, 1) == 0 && tile.action == 1 && command(28) == 1 &&
              record.water == 9000, "Watering did not refill planted soil");
    gCropField->BeginUpdate(4);
    gCropField->Tick(4);
    gCropField->EndUpdate(4);
    check(record.water < 9000 && record.stageProgress > 0 && tile.ground.color == 3,
          "Water was not consumed for growth");
}

void checkRestoredCrops() {
    MtxPtr previous = gCamera->View();
    Mtx view;
    PSMTXIdentity(view);
    gCamera->SetView(view);
    gCropField->visible[209].Set();
    gCropField->visibleSmall[0].Set();
    gCropField->visibleRows[2][0].Set();
    for (u32 day = 1; day < 10; ++day) {
        gClock->Set(0, 0, 0, day, 7, 0, 0);
        gCropField->Tick(0x10);
        gCropField->Draw(0);
    }
    gClock->Set(0, 0, 0, 0, 7, 0, 0);
    DetachCropPlotCollisions(gCropField);
    // Restore the foliage, root and tree states from representative seed records.
    for (s32 i = 3; i <= 24; ++i) {
        auto& record = gSaveGame->crops[i];
        record.field07 = i;
        record.seed = i < 12 ? FirstSeed : i < 19 ? 331 : i < 23 ? 1012 : FirstTreeSeed;
        record.Assign(2, i == 9 || i == 17);
        record.Assign(3, i != 3 && i != 12 && i != 19);
    }
    InitializeCropField(gCropField);
    AttachCropPlotCollisions(gCropField);
    for (s32 i = 3; i <= 24; ++i) {
        const auto& plot = gCropField->tiles[i];
        check(plot.State() == i && plot.collision.enabled && plot.ground.state == 2 &&
                  plot.visual.model && plot.visual.handlers && (i < 19 || plot.visual.object),
              "Restored crop is missing its state, collision or graphics");
        gCropField->visible.Clear();
        gCropField->visible[i].Set();
        gCropField->Draw(0);
    }
    gCropField->BeginUpdate(4);
    gCropField->Tick(4);
    gCropField->EndUpdate(4);
    gCamera->Reset();
    gCamera->matrix = previous;
}

void checkFarmManagers() {
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    AwlCreateFieldManager("map_objects", 1);
    AwlCreateCropField("map_objects", 2);
    check(gFieldManager && gCropField && gFieldManager->ScheduledTask::priority == 0x7002 &&
              gCropField->ScheduledTask::priority == 0x7001, "Field managers failed to register");
    FileBuffer chapter;
    ResourceArchive archive;
    gLoadQueue->Reset();
    check(gLoadQueue->ReadCompressed("mainchapter0.arc.clz", &chapter), "Cannot queue chapter 0");
    gLoadQueue->Wait();
    check(chapter.decoded && archive.Open(chapter.buffer) && gArchives->Mount(&archive),
          "Cannot mount chapter 0");
    gFieldManager->Load();
    ResetCropFieldRecords(gCropField, 0);
    InitializeCropField(gCropField);
    AttachCropPlotCollisions(gCropField);
    check(gFieldManager->resource && gFieldManager->palette && gFieldManager->patches &&
              gCropField->Ready(), "Missing grass or crop field resources");
    checkFields();
    checkPlanting();
    checkRestoredCrops();
    DetachCropPlotCollisions(gCropField);
    ReleaseCropField(gCropField);
    gFieldManager->Unload();
    gArchives->Unmount(&archive);
    archive.Close();
    chapter.Release();
    delete gCropField;
    delete gFieldManager;
    check(!gCropField && !gFieldManager && lowArenaAllocationCount == low &&
              highArenaAllocationCount == high, "Closing the farm managers leaked tasks or allocations");
}

void checkChapter(u32 chapter) {
    gClock->Set(chapter, 0, 0, 0, 5, 0, 0);
    LoadWorldMapResources(chapter, 0, 0, 0);
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    auto* task = AwlCreateMapObjects("map_objects", 1);
    check(task, "Failed to open environment map objects");
    auto& map = *static_cast<MapObjects*>(task);
    check(map.palette && map.palette == GetMapObjectPalette() && mapObjectGpl &&
              mapObjectGpl->Count() == 285, "Missing map object palette or display objects");
    for (u32 i = 0; i < mapObjectGpl->Count(); ++i)
        check(mapObjectInstances[i], "Missing map object instance");
    for (auto& model : mapObjectModels)
        check(model.model && model.skeleton, "Missing map object model or skeleton");
    check(GetModelVariantId(mapObjectLodVariants, 92, 0) == 92 &&
              GetModelVariantId(mapObjectLodVariants, 92, 1) == 95 &&
              GetModelVariantId(mapObjectLodVariants, 91, 1) == 91,
          "Incorrect map object detail variants");
    constexpr u32 counts[] = {516, 534, 540, 540, 541, 541};
    check(map.trees[0]->data->root.count == (chapter == 0 ? 23u : 25u) &&
              map.trees[1]->data->root.count == counts[chapter],
          "Incorrect chapter collision tree sizes");
    for (auto* tree : map.trees) {
        for (u32 i = 0; i < tree->data->root.count; ++i) {
            auto& item = tree->objects[i];
            check(item.condition >= 0 && item.condition <= 10 && item.id.level == -1,
                  "Invalid collision condition or initial fade level");
        }
    }
    checkActors(map, chapter);
    AwlCloseMapObjects(task);
    delete task;
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Closing map objects leaked game arena allocations");
    ReleaseWorldMapResources();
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
    AwlCreateOcclusionManager("map_objects", 1);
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
    AwlCreateRuntimeState("map_objects", 1, 1);
    checkMovement();
    checkFarmManagers();
    checkFarmManagers();
    for (u32 chapter = 0; chapter < 6; ++chapter) checkChapter(chapter);
    checkConditions(save);
    AwlDestroyRuntimeState();
    gDayTimer = nullptr;
} catch (const std::exception& error) {
    std::cerr << "Map object test failed. " << error.what() << '\n';
    return 1;
}
