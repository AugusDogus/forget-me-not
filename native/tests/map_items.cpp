#include "disc.h"
#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/ItemGroups.h"
#include "game/List.inl"
#include "game/LoadQueue.h"
#include "game/MapItemEntity.h"
#include "game/MapItemObjectManager.h"
#include "game/MapWorld.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/world.h"

#include <iostream>
#include <stdexcept>

struct ItemMessage : FieldEvent {
    using FieldEvent::FieldEvent;
};

void InitializeGame();
extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
void LoadItemModelResources();
void SpawnRoomMapItems();
void SpawnRoomMapDrops();
void SpawnMapItem(MapItemObjectManager*, s32, s32, const Vec*, const Vec*);
void SpawnTimedMapItem(MapItemObjectManager*, s32, s32, const Vec*, const Vec*, const GameTime*);
u32 SpawnMapDrop(MapItemObjectManager*, s32, s32, const Vec*, s32);
StoredMapItem* GetMapItemRecord(MapItemDataManager*, u32);
StoredDrop* GetMapDropRecord(MapItemDataManager*, u32);
s32 FindMapDropActorId(MapItemObjectManager*, u32);
void RequestMapItemDespawn();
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
        check(event->kind == 29 && event->target == id, "Incorrect response to pickup request");
        sender = event->sender;
        item = event->item;
        return 0;
    }
};

ItemGroup* findActor(s32 id) {
    auto& actors = gItemGroups->root.all;
    for (auto* link = actors.head.next; link != &actors.tail; link = link->next) {
        if (link->value->id == id) return link->value;
    }
    return nullptr;
}

void collect(s32 id, s32 item) {
    Gatherer player;
    ItemMessage request(id, 3, player.id);
    check(SendActorMessage(&request) == 0 && player.sender == id && player.item == item,
          "Pickup offered the wrong item");
    ItemMessage confirm(id, 28, player.id);
    check(SendActorMessage(&confirm) == 1 && !findActor(id), "Pickup left the item in the field");
}

void checkExpiry(MapItemObjectManager* manager) {
    const s32 id = manager->ids.entries[299];
    auto* records = &gSaveGame->mapItems;
    SpawnTimedMapItem(manager, 1075, 1, &origin, &origin, gClock);
    auto* item = static_cast<MapItemEntity*>(findActor(id));
    check(item, "Timed map item did not spawn");
    item->BeginUpdate(0);
    item->Tick(0);
    item->Tick(0);
    check(item->state == 2 && item->blinkFrames == 30, "Expired item did not start blinking");
    for (s32 frame = 29; frame > 0; --frame) {
        item->BeginUpdate(0);
        check(item->blinkFrames == frame && item->hidden == bool(frame & 1),
              "Expired item blink timing changed");
        gTasks->UpdateQueue::Clear();
    }
    item->BeginUpdate(0);
    check(!findActor(id) && !GetMapItemRecord(records, 0) && manager->ids.count == 300,
          "Expired item retained an actor, record or ID");

    SpawnTimedMapItem(manager, 1075, 1, &origin, &origin, gClock);
    SpawnMapItem(manager, 1076, 1, &origin, &origin);
    RequestMapItemDespawn();
    SpawnRoomMapItems();
    // The original loop advances after deletion. The next record moves into the
    // vacated index and is restored on the following room entry.
    const auto* remaining = GetMapItemRecord(records, 0);
    check(manager->ids.count == 300 && remaining && remaining->id == 1076,
          "Room entry did not retain the item following the expired record");
    SpawnRoomMapItems();
    check(manager->ids.count == 299, "The next room entry did not restore the retained item");
    ItemMessage discard(-1, 40, 0x13b);
    discard.type = 5;
    SendActorMessage(&discard);
}

void checkCapacity(MapItemObjectManager* manager) {
    auto* records = &gSaveGame->mapItems;
    for (u32 i = 0; i < 301; ++i) SpawnMapItem(manager, 1075, 1, &origin, &origin);
    for (u32 i = 0; i < 24; ++i) {
        ++gClock->ticks;
        const u32 stamp = SpawnMapDrop(manager, 1076, 1, &origin, i);
        check(FindMapDropActorId(manager, stamp) == s32(0x72a + i), "Incorrect drop slot");
    }
    check(manager->ids.count == 0 && GetMapItemRecord(records, 299) && !GetMapItemRecord(records, 300) &&
              GetMapDropRecord(records, 23) && !SpawnMapDrop(manager, 1076, 1, &origin, 0),
          "Map item or drop pool capacity changed");
    ItemMessage discard(-1, 40, 0x13b);
    discard.type = 5;
    SendActorMessage(&discard);
    check(manager->ids.count == 300 && !GetMapItemRecord(records, 0) && !GetMapDropRecord(records, 0),
          "Discard left live actors or records in the pool");
}

void checkScene() {
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    auto* manager = AwlCreateWorldItems();
    auto* records = &gSaveGame->mapItems;
    check(manager && manager == gMapItemObjects && manager->ids.count == 300,
          "Map item manager did not initialize its ID stack");
    const s32 id = manager->ids.entries[299];
    Vec point = {4, -1, 5};
    SpawnMapItem(manager, 1075, 1, &point, &origin);
    const auto stamp = SpawnMapDrop(manager, 1076, 1, &point, 3);
    const s32 dropId = FindMapDropActorId(manager, stamp);
    auto* item = static_cast<MapItemEntity*>(findActor(id));
    auto* drop = static_cast<StoredItem*>(findActor(dropId));
    check(item && drop && item->state == 1 && !drop->state && item->model && drop->model &&
              item->data == GetMapItemRecord(records, 0) && drop->data == GetMapDropRecord(records, 0) &&
              item->ScheduledTask::priority == 0xd000 && drop->ScheduledTask::priority == 0xd000 &&
              item->data->id == 1075 && drop->data->id == 1076 && drop->data->stamp == stamp &&
              stamp == gClock->ticks * 8 + 3 && manager->ids.count == 299,
          "Spawned items do not match the save records");
    item->BeginUpdate(0);
    drop->BeginUpdate(0);
    item->Tick(0);
    check(item->state == 0 && item->position.y == drop->position.y &&
              item->UpdateTask::priority == 0x1005 && drop->UpdateTask::priority == 0x1005,
          "Items did not land and register for rendering");
    gTasks->UpdateQueue::Update(0);
    const auto before = awl::gx::stats();
    gTasks->DrawQueue::Draw(0);
    const auto after = awl::gx::stats();
    check(item->DrawTask::priority == 0x2006 && drop->DrawTask::priority == 0x2006 &&
              after.displayLists > before.displayLists && after.unsupported == before.unsupported,
          "Items did not draw their symbol models");
    gTasks->UpdateQueue::Clear();
    gTasks->DrawQueue::Clear();
    RequestMapItemDespawn();
    check(!findActor(id) && !findActor(dropId) && manager->ids.count == 300 &&
              FindMapDropActorId(manager, stamp) == -1 && GetMapItemRecord(records, 0) &&
              GetMapDropRecord(records, 0), "Despawn lost save records or retained actors");
    SpawnRoomMapItems();
    SpawnRoomMapDrops();
    check(findActor(id) && findActor(dropId), "Room entry did not restore items");
    item = static_cast<MapItemEntity*>(findActor(id));
    item->BeginUpdate(0);
    item->Tick(0);
    collect(id, 1075);
    collect(dropId, 1076);
    check(!GetMapItemRecord(records, 0) && !GetMapDropRecord(records, 0),
          "Pickup did not release save records");
    checkExpiry(manager);
    checkCapacity(manager);
    AwlDestroyWorldItems(manager);
    check(!gMapItemObjects && lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Item scene leaked a manager or game allocation");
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
    checkScene();
    gArchives->Unmount(&archive);
} catch (const std::exception& error) {
    std::cerr << "Map item test failed. " << error.what() << '\n';
    return 1;
}
