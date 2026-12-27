#include "disc.h"
#include "game/BirdRecord.h"
#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Horse.h"
#include "game/Item.h"
#include "game/LivestockRecord.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/StoredMapItem.h"
#include "game/Weather.h"
#include "game/Wind.h"
#include "sdk/aram.h"
#include "sdk/card.h"
#include "sdk/dvd.h"
#include "sdk/vi.h"
#include "wlp1/SaveSlot.h"

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <new>
#include <unistd.h>
#include <vector>

void InitializeGame();
extern "C" {
void InitializeFirstChapterSave();
void TickCropLedgerCooldown(CropLedger*, u32);
bool HasSavedDog();
void GetSavedDogIds(s32*, s32*);
s32 ResolveSavedNameIndex(s32);
Horse* CreateHorseRecord(AnimalData*, s32, s32);
CompanionData* CreateSheepOrGoatRecord(AnimalData*, s32, s32, s32);
BirdData* CreateBirdRecord(AnimalData*, s32, s32, s32, s32, s32, s32);
StoredMapItem* CreateTimedMapItemRecord(void*, s32, s32, const Vec&, const Vec&, const GameTime&);
StoredMapItem* CreateMapItemRecord(void*, s32, s32, const Vec&, const Vec&);
StoredDrop* CreateMapDropRecord(void*, s32, s32, const Vec&, s32);
StoredMapItem* GetMapItemRecord(void*, u32);
StoredDrop* GetMapDropRecord(void*, u32);
}

namespace {
// GYWEE9 WLP1, MeasureSaveSlotSize return on the new game card prompt.
constexpr int measured = 0x2679b;
constexpr char filename[] = "AWL";

struct Directory {
    char path[64] = "/tmp/awl-save-XXXXXX";
    Directory() { assert(mkdtemp(path)); }
    ~Directory() { std::filesystem::remove_all(path); }
};

void wait(MemoryCards::Manager& card, bool started) {
    assert(started && !PollMemoryCardOperation(&card, 0));
    awl::vi::retrace();
    assert(PollMemoryCardOperation(&card, 0) && card.channels[0].result == 0);
}

void mount(MemoryCards::Manager& card, const Directory& directory) {
    awl::card::mount(directory.path);
    assert(ProbeMemoryCards(&card));
    wait(card, MountMemoryCardAsync(&card, 0, nullptr, nullptr));
    wait(card, CheckMemoryCardAsync(&card, 0, nullptr));
}

void write(MemoryCards::Manager& card, s32 offset, const u8* data, s32 size) {
    card.channels[0].writeOffset = offset;
    wait(card, WriteMemoryCardFileAsync(&card, 0, data, size, nullptr));
}

void populate(SaveGame& save) {
    InitializeFirstChapterSave();
    save.cropLedger.timer = 2;
    save.eventFlags.counters[EventFlags::CounterCount - 1] = 42;
    save.childStats.entries[5].previousAbility = 345;
    save.ledger.days[9].ticks = 2468;
    TickCropLedgerCooldown(&save.cropLedger, MinuteEvent);
    assert(save.cropLedger.timer == 1);
    assert(save.cropLedger.species.Size() == sizeof(save.cropLedger.species.storage));
    gWind->SetSpeed(2);
    gWind->SetDirection(7);
    assert(!gWind->speed.begin && !gWind->speed.end);
    assert(!gWind->direction.begin && !gWind->direction.end && !gWind->direction.turn);
    auto& cow = *static_cast<Livestock*>(save.animals.livestock[0].Record());
    cow.birthday.ticks = 654321;
    cow.calving.ticks = 123456;
    cow.field1A0 = 1;
    auto& horse = *CreateHorseRecord(&save.animals, -1, 6);
    horse.lastAction.ticks = 32123;
    horse.talked = true;
    auto& sheep = *CreateSheepOrGoatRecord(&save.animals, 24, -1, 6);
    sheep.lastShearing.ticks = 234567;
    sheep.woolScore.value = 42;
    auto& bird = *CreateBirdRecord(&save.animals, 0, 1, -1, 1, -1, 6);
    bird.eggDeadline.ticks = 765432;
    bird.stress.value = 18;
    std::memcpy(save.names.names[0], "Anna", 5);
    std::memcpy(save.names.names[3], "Farm", 5);
    // 529 ten-bit entries leave six unused bits in the final byte.
    auto& quantities = save.ledger.stocks[15].quantities;
    quantities[Stock::Count - 1] = 1023;
    quantities.storage[sizeof(quantities.storage) - 1] |= 0xfc;
    save.report.total = 82;
    save.crops[209].seed = 271;
    save.savedFlags[63].value = -2;
    save.dogMotion.pose.trackedId = 3;
    save.dogMotion.time.ticks = 0x12345678;
    save.pet.time.ticks = 0x87654321;
    GameTime expiry;
    expiry.ticks = 987654;
    auto& items = save.mapItems;
    const Vec position{10, 20, 30}, rotation{4, 5, 6};
    for (const int id : {-1, 0, LastItem + 1}) {
        assert(!CreateMapItemRecord(&items, id, 8, position, rotation));
        assert(!CreateTimedMapItemRecord(&items, id, 4, position, rotation, expiry));
        assert(!CreateMapDropRecord(&items, id, 5, position, 3));
    }
    assert(CreateTimedMapItemRecord(&items, 27, 4, position, rotation, expiry));
    assert(CreateMapItemRecord(&items, 15, 8, rotation, position));
    assert(CreateMapDropRecord(&items, 12, 5, position, 3));
}

void writeSlots(MemoryCards::Manager& card, SaveDataManager& file, SaveGame& save) {
    populate(save);
    assert(MeasureSaveSlotSize(&file) > measured); // Animal records vary by species.
    assert(SaveSlot::TransferSize(&file) == 20 * SaveSlot::BlockSize);
    assert(InitializeEmptySaveFile(&file) && AreSaveSlotsEmpty(&file));
    assert(file.cardStatus.bannerFormat == 5);
    wait(card, CreateMemoryCardFileAsync(&card, 0, filename, SaveSlot::FileSize, nullptr));
    MarkCreatedCardFileOpen(&card, 0);
    write(card, 0, file.buffer, SaveSlot::FileSize);
    wait(card, SetMemoryCardFileStatusAsync(&card, 0, file.cardStatus, nullptr));
    for (int i = 0; i < 2; ++i) {
        save.recordPlayer.recordIndex = i == 0 ? 3 : -1;
        save.dogId = 39 + i;
        save.catId = 41 + i;
        save.spouse = 2 + i;
        save.money.amount.value = 3500 + i;
        gClock->ticks = 36000 + i;
        assert(UpdateSaveFileSlot(&file, i));
        assert(file.cursor == GetSaveSlotBuffer(&file, i) + file.size);
        assert(IsSaveSlotOccupied(&file, i) && VerifySaveFileChecksum(&file));
        // Match the menu's three separate writes, including the final artwork and checksum.
        write(card, GetSaveHeaderWriteOffset(&file), GetSaveHeaderWriteBuffer(&file), SaveSlot::BlockSize);
        write(card, GetSaveSlotWriteOffset(&file, i), GetSaveSlotWriteBuffer(&file, i),
              SaveSlot::TransferSize(&file));
        write(card, 0, file.buffer, SaveSlot::BlockSize);
    }
    assert(UnmountMemoryCard(&card, 0));
}

void checkSlot(SaveDataManager& file, SaveGame& restored, int i, s32 used) {
    assert(IsSaveSlotOccupied(&file, i));
    SaveSlot::Header header{};
    assert(CopySaveSlotHeader(&file, &header, i));
    assert(header.sequence == u32(2 + i) && header.ticks == u32(36000 + i));
    assert(!std::memcmp(header.names[0], "Anna", 5) && !std::memcmp(header.names[1], "Farm", 5));
    assert(header.checksum == ComputeSaveCrc32(&file, GetSaveSlotBuffer(&file, i) + 4,
                                                SaveSlot::TransferSize(&file) - 4));
    gClock->ticks = 0;
    gWind->SetSpeed(0);
    gWind->SetDirection(0);
    assert(LoadSaveSlotData(&file, i));
    assert(file.cursor == GetSaveSlotBuffer(&file, i) + used && gClock->ticks == header.ticks);
    assert(restored.spouse == 2 + i && restored.money.amount.value == 3500 + i);
    const auto& quantities = restored.ledger.stocks[15].quantities;
    assert(quantities.Get(Stock::Count - 1) == 1023);
    assert(quantities.storage[sizeof(quantities.storage) - 1] == 0x03);
    assert(restored.report.total == 82 && restored.crops[209].seed == 271);
    assert(restored.eventFlags.counters[EventFlags::CounterCount - 1] == 42);
    assert(restored.childStats.entries[5].previousAbility == 345);
    assert(restored.ledger.days[9].ticks == 2468);
    assert(restored.cropLedger.timer == 1 && restored.recordPlayer.recordIndex == (i == 0 ? 3 : -1));
    assert(gWind->speed.target == 2 && gWind->direction.target == 7);
    assert(restored.savedFlags[63].value == -2 && restored.shelf.Quantity(FirstSeed) == 2);
    assert(!std::memcmp(header.names[0], restored.names.names[0], 15));
    assert(restored.dogMotion.pose.trackedId == 3 && restored.dogMotion.time.ticks == 0x12345678);
    assert(restored.pet.time.ticks == 0x87654321);
    assert(ResolveSavedNameIndex(39 + i) == 53 && ResolveSavedNameIndex(41 + i) == 54);
    assert(HasSavedDog());
    s32 dog, model;
    GetSavedDogIds(&dog, &model);
    assert(dog == 39 + i && model == 56 + i);
    assert(restored.animals.livestock[0].type == 4);
    const auto& cow = *static_cast<Livestock*>(restored.animals.livestock[0].Record());
    assert(cow.birthday.ticks == 654321 && cow.calving.ticks == 123456 && cow.calving.days == 8);
    assert(cow.field1A0 == 1);
    assert(restored.animals.livestock[1].type == 5 && restored.animals.livestock[2].type == 3);
    assert(restored.animals.birds[0].type == 0);
    const auto& horse = *static_cast<Horse*>(restored.animals.livestock[1].Record());
    const auto& sheep = *static_cast<CompanionData*>(restored.animals.livestock[2].Record());
    const auto& bird = *static_cast<BirdData*>(restored.animals.birds[0].Record());
    assert(horse.lastAction.ticks == 32123 && horse.talked);
    assert(sheep.lastShearing.ticks == 234567 && sheep.woolScore.value == 42);
    assert(bird.eggDeadline.ticks == 765432 && bird.stress.value == 18);
    auto& items = restored.mapItems;
    const auto* first = GetMapItemRecord(&items, 0);
    const auto* next = GetMapItemRecord(&items, 1);
    const auto* drop = GetMapDropRecord(&items, 0);
    assert(first && first->id == 27 && first->room == 4 && first->position.y == 20 &&
           first->rotation.x == 4 && first->expiry.ticks == 987654);
    assert(next && next->id == 15 && next->room == 8 && next->expiry.ticks == 0xffffffff);
    assert(drop && drop->id == 12 && drop->room == 5 && drop->position.z == 30);
    assert(!GetMapItemRecord(&items, 2) && !GetMapDropRecord(&items, 1));
}

// A new diary must not inherit data from an earlier occupant of the heap.
std::vector<u8> freshSlot(u8 fill) {
    alignas(SaveGame) std::byte storage[sizeof(SaveGame)];
    std::memset(storage, fill, sizeof(storage));
    auto* save = ::new (storage) SaveGame;
    // Hold time and randomized grass and pet values constant between runs.
    save->seed = 123;
    for (auto& patch : save->grass) patch.growth = 1;
    save->pet.limit = 12;
    save->pet.variant = 1;
    save->dogMotion.hourLimit = 12;
    save->dogMotion.delay = 2;
    save->dogMotion.interval = 5;
    save->dogMotion.choice = 1;
    SaveDataManager file;
    assert(InitializeEmptySaveFile(&file));
    assert(SerializeSaveSlot(&file, 0));
    const auto* data = GetSaveSlotBuffer(&file, 0);
    std::vector<u8> slot(data, data + SaveSlot::TransferSize(&file));
    save->~SaveGame();
    return slot;
}

void checkBarnStalls() {
    SaveGame save;
    SaveDataManager file;
    assert(InitializeEmptySaveFile(&file));
    auto& stalls = save.barn.stalls;
    stalls[0] = {41, 1, {1, 2, 3}, 0, 2, {4, 5, 6}, {7, 8}};
    stalls[1].mode = 0; // Empty, even if an older card retained a feeding mode.
    stalls[2].animal = 66;
    stalls[3].animal = 67;
    stalls[3].count = 1;
    assert(SerializeSaveSlot(&file, 0));
    assert(SerializeSaveSlot(&file, 1));

    // GYWEE9 WLP1 stall block directly follows the barn feed amount.
    constexpr int offset = 0x8c5;
    auto* data = GetSaveSlotBuffer(&file, 0) + offset;
    const Barn::Stall expected{41, 1, {}, 0, 2, {}, {7, 8}};
    assert(!std::memcmp(data, &expected, sizeof(expected)));
    auto* counts = data + offsetof(Barn::Stall, count);
    counts[sizeof(Barn::Stall)] = 67;
    counts[2 * sizeof(Barn::Stall)] = 65;
    assert(LoadSaveSlotData(&file, 0));
    assert(stalls[1].count == 0 && stalls[2].count == 0 && stalls[3].count == 1);
    counts[0] = 3;
    assert(!LoadSaveSlotData(&file, 0));
    assert(LoadSaveSlotData(&file, 1));
    assert(!std::memcmp(&stalls[0], &expected, sizeof(expected)));
}

void checkInvalidRecords(const std::vector<u8>& bytes, int used) {
    // GYWEE9 WLP1 section boundaries, measured from the start of each slot.
    constexpr int mapItems = 71573;
    constexpr int drops = mapItems + 4 + 300 * 40;
    constexpr int animals = 84157;
    // Animal records vary in size. Count back from the final two-byte report total.
    const int direction = used - 2 - 24;
    const int speed = direction - 20;
    const int record = speed - 34 - 5; // Weather and record selection.
    for (const int offset : {mapItems, mapItems + 4, drops, drops + 4, animals, animals + 4,
                             animals + 16, record, speed, speed + 4, direction, direction + 4}) {
        SaveGame discarded;
        SaveDataManager file;
        std::memcpy(file.buffer, bytes.data(), bytes.size());
        assert(ReadSaveFileHeader(&file));
        const s32 invalid = LastItem + 1;
        std::memcpy(GetSaveSlotBuffer(&file, 0) + offset, &invalid, sizeof(invalid));
        // Retry a different slot containing no animals or map items.
        assert(!CountBirds(&discarded.animals) && !CountLivestock(&discarded.animals));
        assert(SerializeSaveSlot(&file, 1));
        assert(!LoadSaveSlotData(&file, 0));
        assert(LoadSaveSlotData(&file, 1));
        assert(!GetMapItemRecord(&discarded.mapItems, 0) && !GetMapDropRecord(&discarded.mapItems, 0));
        assert(!CountBirds(&discarded.animals) && !CountLivestock(&discarded.animals));
    }
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    DayTimer day;
    gDayTimer = &day;
    Weather weather;
    Wind::Manager wind;
    RuntimeState state;
    Directory directory;
    MemoryCards::Manager card;
    mount(card, directory);
    std::vector<u8> bytes;
    s32 used;
    {
        SaveGame initial;
        SaveDataManager file;
        assert(file.size == measured);
        writeSlots(card, file, initial);
        used = file.size;
        bytes.assign(file.buffer, file.buffer + SaveSlot::FileSize);
    }
    for (int slot = 0; slot < 2; ++slot) {
        mount(card, directory);
        assert(OpenMemoryCardFile(&card, 0, filename));
        assert(HasMemoryCardFileBanner(&card, 0));
        SaveGame restored;
        SaveDataManager file;
        wait(card, ReadMemoryCardFileAsync(&card, 0, file.buffer, SaveSlot::FileSize, nullptr));
        assert(!std::memcmp(bytes.data(), file.buffer, bytes.size()));
        assert(UnmountMemoryCard(&card, 0));
        assert(VerifySaveFileChecksum(&file) && ReadSaveFileHeader(&file));
        checkSlot(file, restored, slot, used);
        file.buffer[GetSaveSlotWriteOffset(&file, slot) + 123] ^= 1;
        assert(!VerifySaveFileChecksum(&file));
    }
    checkBarnStalls();
    checkInvalidRecords(bytes, used);
    assert(freshSlot(0x55) == freshSlot(0xaa));
    gDayTimer = nullptr;
}
