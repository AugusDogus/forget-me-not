#include "sdk/card.h"
#include "sdk/card_image.h"

#include "wlp1/CardMenu.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <utility>

namespace {
using namespace awl::card;
using namespace CardErrors;
using MemoryCards::Callback;
using MemoryCards::FileInfo;
using MemoryCards::Status;
constexpr s32 ready = 0;

struct Slot {
    Storage storage;
    std::unique_ptr<Image> image;
    bool mounted{};
    s32 result{NoCard};
    u32 transferred{};
    std::function<void()> pending{};
};
Slot slot;

s32 access(s32 channel) {
    if (channel < 0 || channel > 1) return Fatal;
    if (channel != 0 || !slot.mounted) return NoCard;
    return slot.result == Busy ? Busy : ready;
}

s32 accessFile(s32 channel, s32 fileNo) {
    if (fileNo < 0 || fileNo >= maxFiles) return Fatal;
    if (const auto error = access(channel)) return error;
    if (!slot.image->files[fileNo].length) return slot.result = NoFile;
    return ready;
}

// The menu polls CARDGetResultCode even for requests without a callback.
// Clear pending and publish the result before a callback can submit more work.
s32 submit(Callback done, u32 bytes, auto operation) {
    slot.result = Busy;
    slot.pending = [=] {
        slot.result = operation();
        if (slot.result == ready) slot.transferred += bytes;
        if (done) done(0, slot.result);
    };
    return ready;
}

s32 commit(auto edit) {
    auto next = std::make_unique<Image>(*slot.image);
    edit(*next);
    if (!slot.storage.save(*next)) return IOError;
    slot.image = std::move(next);
    return ready;
}

u32 timestamp() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now() - sys_days{year{2000}/January/1}).count();
}

void offsets(Status& status) {
    u32 offset = status.iconAddr;
    if (offset == unused) {
        status.bannerFormat = status.iconFormat = status.iconSpeed = 0;
        offset = 0;
    }
    status.offsetBanner = status.offsetBannerTlut = unused;
    switch (status.bannerFormat & 3) {
    case 1: // CI8 banner with its own palette.
        status.offsetBanner = offset;
        status.offsetBannerTlut = offset + 96 * 32;
        offset += 96 * 32 + 512;
        break;
    case 2:
        status.offsetBanner = offset;
        offset += 96 * 32 * 2;
        break;
    }
    bool palette = false;
    for (int i = 0; i < 8; ++i) {
        const int format = (status.iconFormat >> (2 * i)) & 3;
        status.offsetIcon[i] = unused;
        if (format != 1 && format != 2) continue;
        status.offsetIcon[i] = offset;
        offset += 32 * 32 * format;
        palette |= format == 1;
    }
    status.offsetIconTlut = palette ? offset : unused;
    status.offsetData = offset + (palette ? 512 : 0);
}

s32 validate(FileInfo* file, const void* buffer, s32 length, s32 offset, s32 alignment) {
    if (!file || !buffer || length <= 0 || offset < 0 || offset % alignment || length % alignment) {
        return Fatal;
    }
    if (const auto error = accessFile(file->channel, file->fileNo)) return error;
    const auto& entry = slot.image->files[file->fileNo];
    if (file->block < reserved || file->block >= blocks) return slot.result = Fatal;
    if (u32(offset) >= entry.length || u32(length) > entry.length - offset) return slot.result = Limit;
    return ready;
}

void transferred(FileInfo& file, s32 number, s32 offset, s32 length) {
    const s32 last = (offset + length - 1) / sector;
    file.block = slot.image->files[number].block + last;
    file.offset = std::max(offset, last * sector);
    file.length = offset + length - (last + 1) * sector;
}
} // namespace

void awl::card::mount(const std::filesystem::path& directory) {
    if (slot.mounted) throw std::logic_error("Unmount slot A before changing the card directory");
    Slot next;
    next.image = next.storage.load(directory);
    slot = std::move(next);
}

void awl::card::pump() {
    if (auto operation = std::exchange(slot.pending, {})) operation();
}

extern "C" {

void CARDInit() {} // The game calls this for each menu. Slot state survives menu changes.

s32 CARDProbeEx(s32 channel, s32* megabits, s32* sectorSize) {
    if (channel < 0 || channel > 1) return Fatal;
    if (channel != 0 || !slot.image) return NoCard;
    if (megabits) *megabits = 4;
    if (sectorSize) *sectorSize = sector;
    return ready;
}

s32 CARDMountAsync(s32 channel, void* workArea, Callback, Callback done) {
    if (const auto error = CARDProbeEx(channel, nullptr, nullptr)) return error;
    if (slot.result == Busy) return Busy;
    if (!workArea) return Fatal;
    slot.mounted = true;
    return submit(done, reserved * sector, [] { return ready; });
}

s32 CARDUnmount(s32 channel) {
    if (const auto error = access(channel)) return error;
    slot.mounted = false;
    slot.result = NoCard;
    return ready;
}

s32 CARDCheckAsync(s32 channel, Callback done) {
    if (const auto error = access(channel)) return error;
    return submit(done, 0, [] { return slot.image->valid() ? ready : Broken; });
}

s32 CARDFormatAsync(s32 channel, Callback done) {
    if (const auto error = access(channel)) return error;
    return submit(done, reserved * sector, [] {
        return commit([](Image& image) {
            image.files.fill({});
            image.data.fill(0);
        });
    });
}

s32 CARDFreeBlocks(s32 channel, s32* freeBytes, s32* freeFiles) {
    if (const auto error = access(channel)) return error;
    if (freeBytes) *freeBytes = capacity - slot.image->usedBytes();
    if (freeFiles) *freeFiles = maxFiles - slot.image->fileCount();
    return slot.result = ready;
}

s32 CARDGetResultCode(s32 channel) {
    if (channel < 0 || channel > 1) return Fatal;
    return channel == 0 ? slot.result : NoCard;
}

s32 CARDGetXferredBytes(s32 channel) {
    if (channel < 0 || channel > 1) return Fatal;
    return channel == 0 ? std::bit_cast<s32>(slot.transferred) : 0;
}

s32 GetCardTransferByteCount(s32 channel) { return CARDGetXferredBytes(channel); }

s32 CARDOpen(s32 channel, const char* name, FileInfo* file) {
    if (!name || !file) return Fatal;
    file->channel = -1;
    if (const auto error = access(channel)) return error;
    auto number = slot.image->find(name);
    if (number < 0) return slot.result = NoFile;
    *file = {channel, number, 0, 0, slot.image->files[number].block};
    return slot.result = ready;
}

s32 CARDClose(FileInfo* file) {
    if (!file) return Fatal;
    if (const auto error = access(file->channel)) return error;
    file->channel = -1;
    return slot.result = ready;
}

s32 CARDCreateAsync(s32 channel, const char* name, u32 size, FileInfo* file, Callback done) {
    if (!name || !*name || !file || !size || size % sector) return Fatal;
    const auto length = strnlen(name, sizeof(Entry::name) + 1);
    if (length > sizeof(Entry::name)) return NameTooLong;
    if (const auto error = access(channel)) return error;
    if (slot.image->find(name) >= 0) return slot.result = Exists;
    const auto number = slot.image->fileCount();
    if (number == maxFiles) return slot.result = NoEntry;
    const auto used = slot.image->usedBytes();
    if (size > u32(capacity - used)) return slot.result = InsufficientSpace;
    Entry entry{};
    std::memcpy(entry.name, name, length);
    entry.length = size;
    entry.block = reserved + used / sector;
    entry.time = timestamp();
    // Creation updates both FAT and directory. The game's gauge includes both.
    *file = {channel, number, 0, 0, entry.block};
    return submit(done, 2 * sector, [=] {
        return commit([&](Image& image) { image.files[number] = entry; });
    });
}

s32 CARDReadAsync(FileInfo* file, void* buffer, s32 length, s32 offset, Callback done) {
    if (const auto error = validate(file, buffer, length, offset, 512)) return error;
    const auto number = file->fileNo;
    return submit(done, length, [=] {
        const auto& entry = slot.image->files[number];
        std::memcpy(buffer, slot.image->data.data() + (entry.block - reserved) * sector + offset, length);
        transferred(*file, number, offset, length);
        return ready;
    });
}

s32 CARDWriteAsync(FileInfo* file, const void* buffer, s32 length, s32 offset, Callback done) {
    if (const auto error = validate(file, buffer, length, offset, sector)) return error;
    const auto number = file->fileNo;
    return submit(done, length + sector, [=] {
        auto result = commit([&](Image& image) {
            auto& entry = image.files[number];
            std::memcpy(image.data.data() + (entry.block - reserved) * sector + offset, buffer, length);
            entry.time = timestamp();
        });
        if (result == ready) transferred(*file, number, offset, length);
        return result;
    });
}

s32 CARDGetStatus(s32 channel, s32 fileNo, Status* status) {
    if (!status) return Fatal;
    if (const auto error = accessFile(channel, fileNo)) return error;
    const auto& entry = slot.image->files[fileNo];
    std::memcpy(status->fileName, entry.name, sizeof(entry.name));
    std::memcpy(status->gameName, "GYWE", 4);
    std::memcpy(status->company, "E9", 2);
    status->length = entry.length;
    status->time = entry.time;
    status->iconAddr = entry.iconAddr;
    status->iconFormat = entry.iconFormat;
    status->iconSpeed = entry.iconSpeed;
    status->bannerFormat = entry.bannerFormat;
    status->commentAddr = entry.commentAddr;
    offsets(*status);
    return slot.result = ready;
}

s32 CARDSetStatusAsync(s32 channel, s32 fileNo, Status* status, Callback done) {
    if (!status || (status->iconAddr != unused && status->iconAddr >= 512) ||
        (status->commentAddr != unused && status->commentAddr % sector > sector - 64)) return Fatal;
    if (const auto error = accessFile(channel, fileNo)) return error;
    // WLP1 passes a stack copy that expires as soon as this call returns.
    offsets(*status);
    auto entry = slot.image->files[fileNo];
    entry.iconAddr = status->iconAddr;
    entry.iconFormat = status->iconFormat;
    entry.iconSpeed = status->iconSpeed;
    entry.bannerFormat = status->bannerFormat;
    entry.commentAddr = status->commentAddr;
    entry.time = timestamp();
    return submit(done, sector, [=] {
        return commit([&](Image& image) { image.files[fileNo] = entry; });
    });
}

s32 CARDSetAttributesAsync(s32 channel, s32 fileNo, u8 attributes, Callback done) {
    if (attributes & ~0x1c) return NoPermission;
    if (const auto error = accessFile(channel, fileNo)) return error;
    return submit(done, sector, [=] {
        return commit([&](Image& image) { image.files[fileNo].attributes = attributes; });
    });
}

} // extern "C"
