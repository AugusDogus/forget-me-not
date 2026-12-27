#include "disc.h"
#include "sdk/dvd.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

unsigned walk(const awl::Disc& disc, const std::string& path) {
    DVDDir dir;
    check(DVDOpenDir(path.c_str(), &dir), "Could not open DVD directory");
    DVDDirEntry item;
    unsigned count = 0;
    while (DVDReadDir(&dir, &item)) {
        const auto child = path + item.name;
        check(DVDConvertPathToEntrynum(child.c_str()) == static_cast<s32>(item.entryNum),
              "DVD directory entry disagrees with path lookup");
        if (item.isDir) {
            count += walk(disc, child + "/");
        } else {
            DVDFileInfo file{};
            check(DVDFastOpen(item.entryNum, &file), "File index did not open");
            const auto data = disc.file(child);
            check(data.size() == file.length && data.data() == disc.bytes().data() + file.startAddr,
                  "Wrong file offset or length");
            check(DVDClose(&file), "Could not close DVD file");
        }
        ++count;
    }
    DVDRewindDir(&dir);
    check(dir.location == dir.entryNum + 1 && DVDCloseDir(&dir), "DVD directory did not rewind");
    return count;
}

void directories(const awl::Disc& disc) {
    check(walk(disc, "/") == 1668, "Skipped or duplicated a retail DVD entry");
    char path[] = "test/MotionList", parent[] = "../..", file[] = "boy_0_MotionList.bin";
    char name[32]{};
    check(DVDChangeDir(path) && DVDGetCurrentDir(name, sizeof(name)) &&
              std::strcmp(name, "/test/MotionList/") == 0,
          "Current directory did not change");
    check(!DVDGetCurrentDir(name, 4) && name[3] == 0, "Truncated directory name");
    check(!DVDChangeDir(file) && DVDConvertPathToEntrynum("./BOY_0_MotionList.BIN") == 1186 &&
              DVDConvertPathToEntrynum("../../boy_0.arc") == 34 &&
              DVDConvertPathToEntrynum("/boy_0.arc") == 34,
          "Incorrect relative, absolute or mixed-case DVD path");
    check(DVDChangeDir(parent) && DVDConvertPathToEntrynum(".") == 0, "Failed to return to root");
    DVDFileInfo info{};
    check(!DVDOpen("test", &info) && !DVDOpen("boy_0.arc!boy_0.gpl", &info) &&
              !DVDOpen("missing", &info) && !DVDFastOpen(-1, &info),
          "DVD opened a directory, archive member or invalid path");
}

using Results = std::vector<s32>;

void onRead(s32 result, DVDFileInfo* file) {
    const auto state = result == DVD_RESULT_CANCELED ? DVD_STATE_CANCELED : DVD_STATE_END;
    check(DVDGetCommandBlockStatus(&file->cb) == state, "Callback ran before status changed");
    static_cast<Results*>(file->cb.userData)->push_back(result);
}

void onCommand(s32 result, DVDCommandBlock* block) {
    static_cast<Results*>(block->userData)->push_back(result);
}

void reads(const awl::Disc& disc) {
    Results results;
    DVDFileInfo file{};
    file.cb.userData = &results;
    check(DVDOpen("mapdome.gpl", &file) && file.length == 1477 && file.cb.userData == &results,
          "DVDOpen lost the callback context or file length");
    alignas(32) std::array<u8, 1504> data{};
    check(DVDReadPrio(&file, data.data(), data.size(), 0, 2) == 1504 &&
              DVDGetTransferredSize(&file) == 1504 &&
              std::equal(data.begin(), data.end(), disc.bytes().begin() + file.startAddr),
          "DVD must transfer the physical padding following the final partial block");
    check(DVDReadPrio(&file, data.data(), 1536, 0, 2) == DVD_RESULT_FATAL_ERROR &&
              !DVDReadAsyncPrio(&file, data.data(), 32, -1, onRead, 2) &&
              !DVDReadAsyncPrio(&file, data.data(), -1, 0, onRead, 2) &&
              !DVDSeekAsyncPrio(&file, 1478, onRead, 2),
          "DVD accepted an invalid transfer range");
    check(DVDSeekAsyncPrio(&file, 64, onRead, 2) && results.empty(), "Seek completed inline");
    awl::dvd::pump();
    check(results == Results{0} && file.cb.offset == file.startAddr + 64, "Seek offset or result");
    data.fill(0);
    check(DVDReadAsyncPrio(&file, data.data(), 32, 64, onRead, 2) &&
              DVDGetCommandBlockStatus(&file.cb) == DVD_STATE_BUSY && results.size() == 1,
          "Async read did not stay pending");
    awl::dvd::pump();
    check(results == Results{0, 32} && DVDGetTransferredSize(&file) == 32 &&
              std::equal(data.begin(), data.begin() + 32, disc.file("mapdome.gpl").begin() + 64),
          "Async read returned the wrong result");
    check(DVDReadAsyncPrio(&file, data.data(), 64, 0, onRead, 2) &&
              DVDCancelAsync(&file.cb, onCommand) && results.size() == 2,
          "Asynchronous cancellation ran before the caller could set its pending operation");
    awl::dvd::pump();
    check(results == Results{0, 32, DVD_RESULT_CANCELED, 0} && DVDGetTransferredSize(&file) == 0,
          "Canceled transfer completion order");
    check(DVDReadAsyncPrio(&file, data.data(), 32, 0, onRead, 2) && DVDClose(&file),
          "Closing a pending read failed");
    awl::dvd::pump();
    check(results.size() == 5 && results.back() == DVD_RESULT_CANCELED &&
              !DVDReadAsyncPrio(&file, data.data(), 32, 0, onRead, 2),
          "Closed file retained an outstanding read");
}

void queuedReads() {
    Results results;
    DVDFileInfo files[4]{};
    constexpr s32 priorities[] = {3, 2, 0, 0};
    alignas(32) u8 buffer[128]{};
    for (s32 i = 0; i < 4; ++i) {
        auto& file = files[i];
        file.cb.userData = &results;
        check(DVDOpen("mapdome.gpl", &file) &&
                  DVDReadAsyncPrio(&file, buffer, (i + 1) * 32, 0, onRead, priorities[i]) &&
                  DVDGetCommandBlockStatus(&file.cb) == (i ? DVD_STATE_WAITING : DVD_STATE_BUSY),
              "Drive failed to queue a request");
    }
    awl::dvd::pump();
    check(results == Results{32, 96, 128, 64}, "Drive lost active, priority or FIFO order");

    const auto repeat = [](s32 result, DVDFileInfo* file) {
        onRead(result, file);
        check(DVDSeekAsyncPrio(file, 0, onRead, 2), "Cannot reuse a command block in its callback");
    };
    check(DVDReadAsyncPrio(files, buffer, 32, 0, repeat, 2), "Cannot resubmit a read");
    awl::dvd::pump();
    check(results.size() == 5 && DVDGetDriveStatus() == DVD_STATE_BUSY &&
              DVDGetDriveStatus() == DVD_STATE_END && results.size() == 6 && results.back() == 0,
          "A callback's request must wait for the next interrupt or drive polls");
    for (auto& file : files) check(DVDClose(&file), "Could not close a queued file");
}

void streams() {
    Results results;
    DVDFileInfo stream{};
    DVDCommandBlock status{}, cancel{};
    stream.cb.userData = status.userData = cancel.userData = &results;
    check(DVDOpen("sound/ART.adp", &stream) &&
              DVDPrepareStreamAsync(&stream, 0, 32768, onRead) && results.empty(),
          "Could not prepare stream from a DVD offset");
    awl::dvd::pump();
    check(stream.cb.length == stream.length - 32768 && DVDGetStreamErrorStatusAsync(&status, onCommand),
          "Stream did not span the rest of the file");
    awl::dvd::pump();
    check(DVDCancelStreamAsync(&cancel, onCommand), "Could not stop DVD stream");
    awl::dvd::pump();
    check(DVDGetStreamErrorStatusAsync(&status, onCommand), "Could not poll stopped DVD stream");
    awl::dvd::pump();
    check(results == Results{0, 1, 0, 0} && DVDClose(&stream), "Incorrect DVD stream state");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    DVDInit();
    check(DVDGetDriveStatus() == DVD_STATE_NO_DISK && awl::dvd::bytes().empty(),
          "Uninitialized drive reported a disc");
    awl::dvd::mount(disc);
    check(DVDGetDriveStatus() == DVD_STATE_END && awl::dvd::bytes().data() == disc.bytes().data() &&
              awl::dvd::bytes().size() == disc.bytes().size(), "Drive not ready");
    directories(disc);
    reads(disc);
    queuedReads();
    streams();
} catch (const std::exception& error) {
    std::cerr << "DVD test failed. " << error.what() << '\n';
    return 1;
}
