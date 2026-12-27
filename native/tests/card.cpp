#include "sdk/card.h"

#include "wlp1/CardMenu.h"
#include "wlp1/SaveSlot.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace CardErrors;
using MemoryCards::FileInfo;
using MemoryCards::Status;
constexpr auto sector = SaveSlot::BlockSize;
constexpr auto length = SaveSlot::FileSize;
constexpr char name[] = "AWL";
alignas(32) std::array<u8, 5 * sector> work;
int callbacks;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void complete(s32 channel, s32 result) {
    check(channel == 0 && result == 0 && CARDGetResultCode(0) == 0,
          "Card callback did not see its completed operation");
    ++callbacks;
}

void wait(s32 submission, s32 expected = 0) {
    check(submission == 0 && CARDGetResultCode(0) == Busy, "Card operation did not start asynchronously");
    awl::card::pump();
    check(CARDGetResultCode(0) == expected, "Unexpected card completion status");
}

struct Directory {
    char path[64] = "/tmp/awl-card-XXXXXX";
    Directory() {
        check(mkdtemp(path), "Could not create private card test directory");
    }
    ~Directory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
};

void attach(const std::filesystem::path& folder) {
    awl::card::mount(folder);
    CARDInit();
    s32 megabits{}, bytes{};
    check(CARDProbeEx(0, &megabits, &bytes) == 0 && megabits == 4 && bytes == sector,
          "Slot A has the wrong geometry");
    check(CARDProbeEx(1, nullptr, nullptr) == NoCard && CARDProbeEx(2, nullptr, nullptr) == Fatal,
          "Invalid channel or absent slot B reported a card");
    check(CARDCheckAsync(0, nullptr) == NoCard, "Card was accessible before mounting");
    const int before = callbacks;
    wait(CARDMountAsync(0, work.data(), nullptr, complete));
    check(callbacks == before + 1, "Mount callback missing");
    wait(CARDCheckAsync(0, nullptr));
}

void capacity(s32 expectedBytes, s32 expectedFiles) {
    s32 bytes{}, files{};
    check(CARDFreeBlocks(0, &bytes, &files) == 0 && bytes == expectedBytes && files == expectedFiles,
          "Wrong free space or directory capacity");
}

void artwork(const FileInfo& file) {
    Status status{};
    check(CARDGetStatus(0, file.fileNo, &status) == 0 && status.offsetBanner == 0xffffffff &&
              status.offsetData == 0 && status.length == length &&
              std::strcmp(status.fileName, name) == 0 && std::memcmp(status.gameName, "GYWE", 4) == 0 &&
              std::memcmp(status.company, "E9", 2) == 0, "New file metadata is incorrect");
    status.iconAddr = 512;
    check(CARDSetStatusAsync(0, file.fileNo, &status, complete) == Fatal,
          "Accepted an icon outside the first read segment");
    status.iconAddr = 0x44;
    status.commentAddr = sector - 63;
    check(CARDSetStatusAsync(0, file.fileNo, &status, complete) == Fatal,
          "Allowed a comment to straddle two card sectors");
    // Same layout as BuildSaveCardArtwork in wlp1.
    status.commentAddr = 4;
    status.bannerFormat = 5;
    status.iconFormat = 0x15;
    status.iconSpeed = 0x2a;
    check(CARDSetStatusAsync(0, file.fileNo, &status, complete) == 0 &&
              status.offsetBanner == 0x44 && status.offsetBannerTlut == 0xc44 &&
              status.offsetIcon[0] == 0xe44 && status.offsetIcon[1] == 0x1244 &&
              status.offsetIcon[2] == 0x1644 && status.offsetIcon[3] == 0xffffffff &&
              status.offsetIconTlut == 0x1a44 && status.offsetData == 0x1c44,
          "Wrong banner or shared icon palette offsets");
    // WLP1 passes a temporary Status and never keeps it alive for the callback.
}

void roundTrip(const std::filesystem::path& directory, FileInfo& file, s32 start) {
    std::vector<u8> bytes(length), output(length);
    for (std::size_t i = 0; i < bytes.size(); ++i) bytes[i] = (i ^ (i >> 8)) & 255;
    check(CARDSetAttributesAsync(0, file.fileNo, 0x20, nullptr) == NoPermission,
          "Accepted unsupported global permissions");
    wait(CARDSetAttributesAsync(0, file.fileNo, 4, nullptr));
    wait(CARDWriteAsync(&file, bytes.data(), length, 0, nullptr));
    check(GetCardTransferByteCount(0) - start == 0x66000,
          "Transfer count disagrees with the file creation gauge");
    artwork(file);
    awl::card::pump();
    check(CARDGetResultCode(0) == 0, "Artwork metadata did not commit");
    std::fill_n(bytes.data() + sector, sector, 0x5a);
    wait(CARDWriteAsync(&file, bytes.data() + sector, sector, sector, complete));
    check(CARDReadAsync(&file, output.data(), sector, length, complete) == Limit &&
              CARDReadAsync(&file, output.data(), 513, 0, complete) == Fatal &&
              CARDWriteAsync(&file, bytes.data(), 512, 0, complete) == Fatal &&
              CARDWriteAsync(&file, bytes.data(), sector, -sector, complete) == Fatal,
          "Accepted an unaligned or out-of-range card transfer");
    check(CARDClose(&file) == 0 && file.channel == -1, "Close left the file open");
    check(CARDUnmount(0) == 0 && CARDGetResultCode(0) == NoCard, "Unmount left the card mounted");
    attach(directory);
    check(CARDOpen(0, name, &file) == 0 && file.fileNo == 0, "Saved file missing after remount");
    Status status{};
    check(CARDGetStatus(0, file.fileNo, &status) == 0 && status.offsetData == 0x1c44 &&
              status.iconSpeed == 0x2a && status.commentAddr == 4, "Artwork was lost after remount");
    const auto before = callbacks;
    check(CARDReadAsync(&file, output.data(), length, 0, complete) == 0 && callbacks == before &&
              CARDUnmount(0) == Busy && CARDClose(&file) == Busy &&
              CARDWriteAsync(&file, bytes.data(), sector, 0, nullptr) == Busy,
          "A pending read accepted conflicting work or ran its callback inline");
    awl::card::pump();
    check(callbacks == before + 1 && bytes == output && file.block == 5 + length / sector - 1,
          "Partial write changed other sectors, callback missing or wrong final file block");
    std::array<u8, 1024> partial{};
    wait(CARDReadAsync(&file, partial.data(), 1024, sector - 512, nullptr));
    check(std::equal(partial.begin(), partial.end(), bytes.begin() + sector - 512),
          "Segment read across a block boundary returned the wrong bytes");
    const auto path = directory / "GYWEE9.awlcard";
    const auto backup = directory / "original";
    std::filesystem::rename(path, backup);
    std::ofstream(path) << "placeholder";
    std::array<u8, sector> newHeader{};
    wait(CARDWriteAsync(&file, newHeader.data(), sector, 0, nullptr), IOError);
    check(std::filesystem::file_size(path) == 11, "Overwrote another file after the slot image changed");
    std::filesystem::remove(path);
    std::filesystem::rename(backup, path);
    wait(CARDReadAsync(&file, newHeader.data(), sector, 0, nullptr));
    check(std::equal(newHeader.begin(), newHeader.end(), bytes.begin()), "Failed write changed the card");
    check(CARDClose(&file) == 0, "Could not close saved file");
}

void reformat(const std::filesystem::path& directory) {
    FileInfo file{};
    check(CARDCreateAsync(0, name, sector, &file, complete) == Exists &&
              CARDCreateAsync(0, "oversize", 13 * sector, &file, complete) == InsufficientSpace &&
              CARDCreateAsync(0, "bad size", sector - 1, &file, complete) == Fatal &&
              CARDCreateAsync(0, "123456789012345678901234567890123", sector, &file, nullptr) == NameTooLong,
          "Accepted an invalid file or duplicate name");
    const char fullName[] = "12345678901234567890123456789012";
    wait(CARDCreateAsync(0, fullName, 12 * sector, &file, nullptr));
    check(file.fileNo == 1 && file.block == 5 + length / sector && CARDClose(&file) == 0 &&
              CARDOpen(0, fullName, &file) == 0 && CARDClose(&file) == 0, "32-byte name did not round trip");
    capacity(0, 125);
    const auto other = directory / "unrelated.gci";
    std::ofstream(other) << "keep";
    wait(CARDFormatAsync(0, nullptr));
    check(CARDUnmount(0) == 0, "Formatted card would not unmount");
    attach(directory);
    capacity(59 * sector, 127);
    check(CARDOpen(0, name, &file) == NoFile && CARDOpen(0, fullName, &file) == NoFile &&
              std::filesystem::file_size(other) == 4, "Format left card files or changed unrelated files");
    check(CARDUnmount(0) == 0, "Could not unmount the empty card");
}

void invalidImage(const std::filesystem::path& directory) {
    const auto path = directory / "GYWEE9.awlcard";
    std::ofstream(path) << "damaged";
    try {
        awl::card::mount(directory);
    } catch (const std::runtime_error&) {
        check(std::filesystem::file_size(path) == 7, "Invalid card image was modified");
        return;
    }
    throw std::runtime_error("Accepted a truncated card image as an empty card");
}
} // namespace

int main() try {
    Directory temp;
    CARDInit();
    check(CARDProbeEx(0, nullptr, nullptr) == NoCard && CARDGetResultCode(0) == NoCard &&
              CARDMountAsync(0, work.data(), nullptr, complete) == NoCard && callbacks == 0,
          "Slot A should be absent without an explicit card directory");
    attach(temp.path);
    capacity(59 * sector, 127);
    FileInfo file{};
    check(CARDOpen(0, name, &file) == NoFile && file.channel == -1, "Missing file opened");
    const auto start = GetCardTransferByteCount(0);
    wait(CARDCreateAsync(0, name, length, &file, complete));
    check(file.channel == 0 && file.fileNo == 0 && file.block == 5, "Invalid initial file handle");
    capacity(59 * sector - length, 126);
    roundTrip(temp.path, file, start);
    reformat(temp.path);
    invalidImage(temp.path);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
