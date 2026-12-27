#include <cassert>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/SavedNames.h"
#include "wlp1/SaveSlot.h"

GameClock* gClock;

void* operator new[](size_t size, const char*, long) {
    return ::operator new[](size);
}

// The retail slot writer reads the name list at this offset in SaveGame.
static struct {
    u8 prefix[0x11D00];
    SavedNames names;
} save;

// A single payload field stands in for the full game section list.
static s32 amount;

extern "C" {
u8* gSaveGame = reinterpret_cast<u8*>(&save);
u32 lbl_2_bss_450[256];

void TransferGameSaveSections(SaveDataManager* file, SaveStream::Mode mode) {
    file->mode = mode;
    if (mode == SaveStream::Measure) {
        file->size = sizeof(SaveSlot::Header);
    }
    file->TransferInt(&amount);
}
}

static void checkTransfers() {
    SaveDataManager file;
    SaveStream& stream = file;
    assert(file.cursor == nullptr);
    assert(file.size == 0x30);
    assert(file.mode == SaveStream::Measure);

    u8 data[] = {0x45, 0x67, 0x89};
    s32 value = -1234567;
    u8 packed[] = {0x53, 0xA1, 0xF6};
    PackedArray bits(10, sizeof(packed), packed, 0);
    file.size = 0;
    stream.Peek(data, sizeof(data));
    assert(file.size == 0);
    stream.Transfer(data, sizeof(data));
    stream.TransferInt(&value);
    stream.TransferBits(&bits);
    assert(file.size == 10 && !file.cursor);

    stream.mode = SaveStream::Write;
    file.cursor = file.buffer;
    stream.Peek(data, sizeof(data));
    assert(file.cursor == file.buffer && std::memcmp(file.buffer, data, 3) == 0);
    data[0] = 0xAB;
    stream.Transfer(data, sizeof(data));
    stream.TransferInt(&value);
    stream.TransferBits(&bits);
    assert(file.cursor == file.buffer + 10);
    assert(std::memcmp(file.buffer, data, 3) == 0);
    assert(std::memcmp(file.buffer + 3, &value, 4) == 0);
    assert(std::memcmp(file.buffer + 7, packed, 3) == 0);
    assert(file.buffer[10] == 0);

    stream.mode = SaveStream::Read;
    file.cursor = file.buffer;
    u8 restored[3] = {};
    stream.Peek(restored, 1);
    assert(restored[0] == 0xAB && file.cursor == file.buffer);
    stream.Transfer(restored, sizeof(restored));
    assert(std::memcmp(data, restored, 3) == 0);
    value = 0;
    bits.FillBytes(0);
    stream.TransferInt(&value);
    stream.TransferBits(&bits);
    assert(value == -1234567);
    assert(bits.Get(0) == 0x153 && bits.Get(1) == 0x1A8);
    assert(packed[2] == 0xF6);
    assert(file.cursor == file.buffer + 10 && file.size == 10);
}

static void checkNames() {
    SavedNames names;
    for (const auto& name : names.names) {
        for (u8 byte : name) assert(byte == 0);
    }
    const u8 name[] = "Fourteen Chars";
    static_assert(sizeof(name) == SavedNames::Capacity, "Name including terminator");
    SetSavedName(&names, SavedNames::Count - 1, name);
    assert(std::memcmp(GetSavedName(&names, 57), name, sizeof(name)) == 0);
    alignas(2) const u8 encoded[] = {0x81, 0x40, 'A', 0};
    SetSavedName(&names, 0, encoded);
    assert(std::memcmp(GetSavedName(&names, 0), encoded, sizeof(encoded)) == 0);

    SaveDataManager file;
    file.mode = SaveStream::Measure;
    file.size = 0;
    names.Transfer(static_cast<SaveStream*>(&file));
    assert(file.size == 58 * 15);
    file.mode = SaveStream::Write;
    file.cursor = file.buffer;
    names.Transfer(static_cast<SaveStream*>(&file));
    assert(file.cursor == file.buffer + file.size);
    assert(std::memcmp(file.buffer, names.names, file.size) == 0);
    SavedNames restored;
    file.mode = SaveStream::Read;
    file.cursor = file.buffer;
    restored.Transfer(static_cast<SaveStream*>(&file));
    assert(std::memcmp(restored.names, names.names, sizeof(names.names)) == 0);
}

static void checkSlotOffsets() {
    SaveDataManager file;
    assert(GetSaveHeaderWriteOffset(&file) == 0x2000);
    assert(GetSaveHeaderWriteBuffer(&file) == file.buffer + 0x2000);
    const struct {
        s32 measured, second;
    } cases[] = {
        {0x2C, 0x6000}, {0x1FFF, 0x6000}, {0x2000, 0x8000},
        {0x2001, 0x8000}, {0x3FFF, 0x8000}, {0x4000, 0xA000},
    };
    for (const auto& test : cases) {
        file.size = test.measured;
        assert(SaveSlot::TransferSize(&file) == test.second - 0x4000);
        assert(GetSaveSlotWriteOffset(&file, 0) == 0x4000);
        assert(GetSaveSlotWriteOffset(&file, 1) == test.second);
        assert(GetSaveSlotWriteBuffer(&file, 0) == file.buffer + 0x4000);
        assert(GetSaveSlotWriteBuffer(&file, 1) == file.buffer + test.second);
    }

    // A slot that fits a block exactly still clears and checksums another block.
    file.size = 0x2000;
    std::memset(file.buffer + 0x4000, 0x5A, 0x4001);
    assert(SerializeSaveSlot(&file, 0));
    assert(file.buffer[0x6000] == 0 && file.buffer[0x7FFF] == 0);
    assert(file.buffer[0x8000] == 0x5A);
    SaveSlot::Header header;
    assert(CopySaveSlotHeader(&file, &header, 0));
    assert(header.checksum == ComputeSaveCrc32(&file, file.buffer + 0x4004, 0x3FFC));
}

static void checkHeader() {
    SaveDataManager file;
    static_assert(sizeof(file.header) == 0x18, "File header size");
    const u8 check[] = "123456789";
    // CRC-32/BZIP2 uses a non-reflected polynomial and a final complement.
    assert(ComputeSaveCrc32(&file, check, 9) == 0xFC891918);
    assert(ComputeSaveCrc32(&file, check, 0) == 0);

    std::memset(file.buffer, 0xA5, 0x5E000);
    file.cardStatus = {};
    file.header.usedSlots = 3;
    file.header.fields[0] = 7;
    file.header.fields[1] = 9;
    file.header.sequence = 123;
    file.header.flags = 0x80;
    assert(InitializeEmptySaveFile(&file) == 1);
    assert(AreSaveSlotsEmpty(&file));
    assert(file.header.usedSlots == 0 && file.header.sequence == 1);
    assert(file.header.slots[0] == 0 && file.header.slots[1] == 1);
    assert(!file.header.fields[0] && !file.header.fields[1] && !file.header.flags);
    assert(file.buffer[0x5DFFF] == 0 && VerifySaveFileChecksum(&file));

    u8* block = file.buffer + 0x2000;
    std::memset(block, 0xA5, 0x2000);
    file.buffer[0x1FFF] = 1;
    file.buffer[0x4000] = 2;
    file.header.usedSlots = 2;
    file.header.sequence = 0x12563478;
    file.header.slots[1] = 0x21;
    file.header.flags = 0x1234;
    assert(WriteSaveFileHeader(&file) == 1);
    assert(file.header.checksum == ComputeSaveCrc32(&file, block + 4, 20));
    assert(std::memcmp(&file.header, block, 0x18) == 0);
    for (int i = 0x18; i < 0x2000; ++i) assert(block[i] == 0);
    assert(file.buffer[0x1FFF] == 1 && file.buffer[0x4000] == 2);

    SaveDataManager::Header expected = file.header;
    file.header = {};
    assert(ReadSaveFileHeader(&file) == 1);
    assert(std::memcmp(&file.header, &expected, 0x18) == 0);
    assert(!AreSaveSlotsEmpty(&file));
    assert(!IsSaveSlotOccupied(&file, 0) && IsSaveSlotOccupied(&file, 1));

    u32 crc = ComputeSaveFileChecksum(&file);
    assert(crc == ComputeSaveCrc32(&file, file.buffer + 4, 0x5E000 - 4));
    StoreSaveFileChecksum(&file);
    file.checksum = 0;
    ReadSaveFileChecksum(&file);
    assert(file.checksum == crc);
    file.checksum = 0xDEADBEEF;
    for (int offset : {0, 4, 0x2000, 0x4000, 0x5DFFF}) {
        file.buffer[offset] ^= 0x80;
        assert(!VerifySaveFileChecksum(&file));
        assert(file.checksum == 0xDEADBEEF);
        file.buffer[offset] ^= 0x80;
        assert(VerifySaveFileChecksum(&file));
        assert(file.checksum == 0xDEADBEEF);
    }
}

static void checkSlotRoundTrip() {
    static_assert(sizeof(SaveSlot::Header) == 0x2C, "Slot header size");
    static_assert(offsetof(SaveSlot::Header, ticks) == 0x28, "Saved clock location");
    SaveDataManager file;
    file.cardStatus = {};
    assert(InitializeEmptySaveFile(&file));
    const u8 player[] = "Farmer";
    const u8 farm[] = "Fern Meadow";
    SetSavedName(&save.names, 0, player);
    SetSavedName(&save.names, 3, farm);
    gClock->Set(1, 0, 1, 2, 8, 10, 5);
    u32 firstTime = gClock->ticks;
    amount = 1700;
    assert(UpdateSaveFileSlot(&file, 0) == 1);
    assert(file.header.sequence == 2 && file.header.usedSlots == 1);
    assert(file.header.slots[0] == 0x20 && file.header.slots[1] == 1);
    assert(file.mode == SaveStream::Write && file.cursor == file.buffer + 0x4030);
    assert(VerifySaveFileChecksum(&file));

    SaveSlot::Header first;
    assert(CopySaveSlotHeader(&file, &first, 0));
    assert(first.sequence == 2 && first.ticks == firstTime);
    assert(std::memcmp(first.names[0], player, sizeof(player)) == 0);
    assert(std::memcmp(first.names[1], farm, sizeof(farm)) == 0);
    assert(first.checksum == ComputeSaveCrc32(&file, file.buffer + 0x4004, 0x1FFC));

    gClock->AddDays(2);
    u32 secondTime = gClock->ticks;
    amount = -39;
    file.header.sequence = 0xFFFFFFFF;
    assert(UpdateSaveFileSlot(&file, 1) == 1);
    assert(file.header.sequence == 0 && file.header.usedSlots == 3);
    assert(file.header.slots[0] == 0x20 && file.header.slots[1] == 0x21);
    assert(VerifySaveFileChecksum(&file));
    SaveSlot::Header second;
    assert(CopySaveSlotHeader(&file, &second, 1));
    assert(second.sequence == 0 && second.ticks == secondTime);
    assert(second.checksum == ComputeSaveCrc32(&file, file.buffer + 0x6004, 0x1FFC));

    amount = 0;
    gClock->ticks = 0;
    assert(LoadSaveSlotData(&file, 0) == 1);
    assert(amount == 1700 && gClock->ticks == firstTime);
    assert(file.mode == SaveStream::Read && file.cursor == file.buffer + 0x4030);
    assert(LoadSaveSlotData(&file, 1) == 1);
    assert(amount == -39 && gClock->ticks == secondTime);
    assert(file.cursor == file.buffer + 0x6030);
}

void checkCardArtwork();

int main() {
    GameClock clock;
    checkCardArtwork();
    checkTransfers();
    checkNames();
    checkSlotOffsets();
    checkHeader();
    checkSlotRoundTrip();
}
