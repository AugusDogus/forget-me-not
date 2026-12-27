#include "sdk/dvd.h"

#include "disc.h"
#include "dolphin/arc.h"
#include "sdk/ai.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// Command numbers are part of DVDCommandBlock's public state.
enum Command : u32 { Read = 1, Seek = 2, PrepareStream = 6, CancelStream = 7, StreamStatus = 9 };

struct Request {
    DVDCommandBlock* block;
    s32 priority;
    u64 serial;
    bool canceled{};
    DVDCBCallback onCancel{};
};

struct Drive {
    const awl::Disc* disc{};
    ARCHandle table{};
    std::vector<Request> requests;
    u64 serial{};
    unsigned polls{};
};

Drive drive;

bool directory(u32 index) {
    return (drive.table.FSTStart[index].typeAndName >> 24) != 0;
}

char* name(u32 index) {
    return drive.table.FSTStringStart + (drive.table.FSTStart[index].typeAndName & 0x00ffffff);
}

auto pending(const DVDCommandBlock* block) {
    return std::find_if(drive.requests.begin(), drive.requests.end(),
                        [block](const Request& request) { return request.block == block; });
}

// SDK calls are serialized by the cooperative host scheduler. An active
// command finishes first. Waiting commands run in priority order, FIFO on ties.
bool submit(DVDCommandBlock* block, Command command, u32 offset, u32 length, void* dest,
            DVDCBCallback callback, s32 priority) {
    auto& requests = drive.requests;
    if (!block || !drive.disc || priority < 0 || priority > 3 ||
        pending(block) != requests.end()) return false;
    block->command = command;
    block->state = requests.empty() ? DVD_STATE_BUSY : DVD_STATE_WAITING;
    block->offset = offset;
    block->length = length;
    block->addr = dest;
    block->currTransferSize = 0;
    block->transferredSize = 0;
    block->callback = callback;
    auto next = requests.begin();
    if (next != requests.end()) {
        ++next;
        while (next != requests.end() && next->priority <= priority) ++next;
    }
    requests.insert(next, {block, priority, ++drive.serial});
    return true;
}

void notifyFile(s32 result, DVDCommandBlock* block) {
    // cb is the first member of DVDFileInfo, just as in dvdfs.c.
    static_assert(offsetof(DVDFileInfo, cb) == 0);
    auto* file = reinterpret_cast<DVDFileInfo*>(block);
    if (file->callback) file->callback(result, file);
}

bool submitFile(DVDFileInfo* file, Command command, u32 offset, u32 length, void* dest,
                DVDCallback callback, s32 priority) {
    if (!file || !file->startAddr || offset > file->length) return false;
    // DvdFile rounds its transfer up to a cache line. The drive reads the
    // actual bytes beyond EOF, up to 31 bytes of physical disc padding.
    const u32 padding = command == Read ? DVD_MIN_TRANSFER_SIZE - 1 : 0;
    const u64 start = u64(file->startAddr) + offset;
    if (u64(offset) + length > u64(file->length) + padding || start + length > awl::DiscImage::size)
        return false;
    if (!submit(&file->cb, command, static_cast<u32>(start), length, dest, notifyFile, priority))
        return false;
    file->callback = callback;
    return true;
}

void finish(std::vector<Request>::iterator position) {
    // Detach before invoking game code. LoadQueue can close, reuse or destroy
    // the same file from a callback, or resume a second thread that does so.
    const Request request = *position;
    drive.requests.erase(position);
    if (!drive.requests.empty()) drive.requests.front().block->state = DVD_STATE_BUSY;
    drive.polls = 0;
    auto* block = request.block;
    s32 result = DVD_RESULT_GOOD;
    if (request.canceled) {
        block->state = DVD_STATE_CANCELED;
        result = DVD_RESULT_CANCELED;
    } else {
        block->state = DVD_STATE_END;
        switch (block->command) {
        case Read:
            if (block->length) {
                std::memcpy(block->addr, drive.disc->bytes(block->offset, block->length).data(), block->length);
            }
            block->currTransferSize = block->transferredSize = block->length;
            result = static_cast<s32>(block->length);
            break;
        case Seek: break;
        case PrepareStream:
            awl::ai::prepareDisc(drive.disc->bytes(block->offset, block->length));
            break;
        case CancelStream: awl::ai::stopDisc(); break;
        case StreamStatus: result = awl::ai::discActive(); break;
        }
    }
    if (block->callback) block->callback(result, block);
    if (request.onCancel) request.onCancel(DVD_RESULT_GOOD, block);
}

s32 wait(DVDCommandBlock* block) {
    while (pending(block) != drive.requests.end()) finish(drive.requests.begin());
    return block->state == DVD_STATE_CANCELED ? DVD_RESULT_CANCELED
                                             : static_cast<s32>(block->transferredSize);
}
} // namespace

namespace awl::dvd {
void mount(const Disc& disc) {
    if (!drive.requests.empty()) throw std::logic_error("Cannot change discs during a DVD transfer");
    drive.disc = &disc;
    drive.table = disc.filesystem();
    ai::stopDisc();
    drive.polls = 0;
}

Bytes bytes() {
    return drive.disc ? drive.disc->bytes() : Bytes{};
}

Bytes bytes(std::size_t offset, std::size_t length) {
    return drive.disc ? drive.disc->bytes(offset, length) : Bytes{};
}

void pump() {
    const auto submitted = drive.serial;
    while (!drive.requests.empty() && drive.requests.front().serial <= submitted) {
        finish(drive.requests.begin());
    }
}
} // namespace awl::dvd

extern "C" {
void DVDInit() {
    drive.table.currDir = 0;
}

s32 DVDGetDriveStatus() {
    if (!drive.disc) return DVD_STATE_NO_DISK;
    // DvdFile::Read and ReadMovieFile spin in the error handler without a
    // retrace. Repeated polls also allow the pending interrupt to run.
    if (!drive.requests.empty() && ++drive.polls >= 2) awl::dvd::pump();
    return drive.requests.empty() ? DVD_STATE_END : DVD_STATE_BUSY;
}

s32 DVDGetCommandBlockStatus(const DVDCommandBlock* block) {
    return block ? block->state : DVD_STATE_FATAL_ERROR;
}

s32 DVDConvertPathToEntrynum(const char* path) {
    if (!path || !drive.disc) return -1;
    return ARCConvertPathToEntrynum(&drive.table, path);
}

BOOL DVDFastOpen(s32 entry, DVDFileInfo* file) {
    ARCFileInfo location{};
    if (!file || pending(&file->cb) != drive.requests.end() ||
        !ARCFastOpen(&drive.table, entry, &location)) return FALSE;
    file->startAddr = location.startOffset;
    file->length = location.length;
    file->callback = nullptr;
    // DvdFile::Reset and DiscStream set cb.userData before opening the file.
    file->cb.state = DVD_STATE_END;
    file->cb.transferredSize = 0;
    return TRUE;
}

BOOL DVDOpen(const char* path, DVDFileInfo* file) {
    return DVDFastOpen(DVDConvertPathToEntrynum(path), file);
}

BOOL DVDClose(DVDFileInfo* file) {
    if (!file) return FALSE;
    file->startAddr = 0;
    DVDCancel(&file->cb);
    return TRUE;
}

BOOL DVDChangeDir(char* path) {
    const auto entry = DVDConvertPathToEntrynum(path);
    if (entry < 0 || !directory(entry)) return FALSE;
    drive.table.currDir = entry;
    return TRUE;
}

BOOL DVDGetCurrentDir(char* path, u32 size) {
    if (!path || !size || !drive.disc) return FALSE;
    std::string current = "/";
    for (auto i = drive.table.currDir; i; i = drive.table.FSTStart[i].parentOrPosition) {
        current = "/" + std::string(name(i)) + current;
    }
    const auto length = std::min<std::size_t>(current.size(), size - 1);
    std::memcpy(path, current.c_str(), length);
    path[length] = 0;
    return length == current.size();
}

BOOL DVDFastOpenDir(s32 entry, DVDDir* dir) {
    const auto index = static_cast<u32>(entry);
    if (!dir || index >= drive.table.entryNum || !directory(index)) return FALSE;
    *dir = {index, index + 1, drive.table.FSTStart[index].nextOrLength};
    return TRUE;
}

BOOL DVDOpenDir(const char* path, DVDDir* dir) {
    return DVDFastOpenDir(DVDConvertPathToEntrynum(path), dir);
}

BOOL DVDReadDir(DVDDir* dir, DVDDirEntry* item) {
    if (!dir || !item || dir->location <= dir->entryNum || dir->location >= dir->next ||
        dir->next > drive.table.entryNum) return FALSE;
    const u32 index = dir->location;
    *item = {index, directory(index), name(index)};
    dir->location = item->isDir ? drive.table.FSTStart[index].nextOrLength : index + 1;
    return TRUE;
}

void DVDRewindDir(DVDDir* dir) {
    if (dir) dir->location = dir->entryNum + 1;
}

BOOL DVDCloseDir(DVDDir* dir) {
    if (!dir) return FALSE;
    *dir = {};
    return TRUE;
}

BOOL DVDReadAsyncPrio(DVDFileInfo* file, void* dest, s32 length, s32 offset,
                      DVDCallback callback, s32 priority) {
    return dest && length >= 0 && offset >= 0 &&
           submitFile(file, Read, offset, length, dest, callback, priority);
}

s32 DVDReadPrio(DVDFileInfo* file, void* dest, s32 length, s32 offset, s32 priority) {
    if (!DVDReadAsyncPrio(file, dest, length, offset, nullptr, priority)) return DVD_RESULT_FATAL_ERROR;
    return wait(&file->cb);
}

BOOL DVDSeekAsyncPrio(DVDFileInfo* file, s32 offset, DVDCallback callback, s32 priority) {
    return offset >= 0 && submitFile(file, Seek, offset, 0, nullptr, callback, priority);
}

s32 DVDSeekPrio(DVDFileInfo* file, s32 offset, s32 priority) {
    if (!DVDSeekAsyncPrio(file, offset, nullptr, priority)) return DVD_RESULT_FATAL_ERROR;
    return wait(&file->cb);
}

s32 DVDGetTransferredSize(DVDFileInfo* file) {
    return file ? static_cast<s32>(file->cb.transferredSize) : DVD_RESULT_FATAL_ERROR;
}

BOOL DVDCancelAsync(DVDCommandBlock* block, DVDCBCallback callback) {
    if (!block) return FALSE;
    const auto command = pending(block);
    if (command == drive.requests.end()) {
        if (callback) callback(DVD_RESULT_GOOD, block);
    } else {
        if (command->canceled) return FALSE;
        command->canceled = true;
        command->onCancel = callback;
    }
    return TRUE;
}

s32 DVDCancel(DVDCommandBlock* block) {
    if (!block) return DVD_RESULT_FATAL_ERROR;
    const auto command = pending(block);
    if (command != drive.requests.end()) {
        command->canceled = true;
        finish(command);
    }
    return DVD_RESULT_GOOD;
}

BOOL DVDPrepareStreamAsync(DVDFileInfo* file, u32 length, u32 offset, DVDCallback callback) {
    if (!file || offset >= file->length) return FALSE;
    if (!length) length = file->length - offset;
    if ((file->startAddr + offset) % 32768 || length % 32768) return FALSE;
    return submitFile(file, PrepareStream, offset, length, nullptr, callback, 1);
}

BOOL DVDGetStreamErrorStatusAsync(DVDCommandBlock* block, DVDCBCallback callback) {
    return submit(block, StreamStatus, 0, 0, nullptr, callback, 1);
}

BOOL DVDCancelStreamAsync(DVDCommandBlock* block, DVDCBCallback callback) {
    return submit(block, CancelStream, 0, 0, nullptr, callback, 1);
}
}
