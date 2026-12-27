// Deterministic host substitutes for the GameCube file, allocator and thread APIs.
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <new>
#include <set>
#include <string>
#include <vector>

#include "disc.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"

struct Entry {
    std::string name;
    std::vector<u8> data;
};

static std::vector<Entry> disc;
static std::set<void*> blocks;
static u8 aram[0x1000000 - 0xA04000];
u8 __lower_map[256];
DvdErrorScreen* gDvdErrorScreen;

// Retail file buffers are always aligned to the DVD transfer size.
void* operator new[](size_t size) {
    void* data;
    if (posix_memalign(&data, 32, size ? size : 32)) {
        throw std::bad_alloc();
    }
    return data;
}

void operator delete[](void* data) noexcept {
    std::free(data);
}

void* operator new(size_t size, const char*, long) { return ::operator new(size); }
void* operator new[](size_t size, const char*, long) { return ::operator new[](size); }

void* Allocate(u32 size, const char*, s32) {
    void* block = new u8[size];
    assert(blocks.insert(block).second);
    return block;
}

void Release(void* block) {
    assert(blocks.erase(block) == 1);
    delete[] static_cast<u8*>(block);
}

extern "C" bool IsAddressInLowArenaBlock(void* block, void* address) {
    assert(block == address);
    return blocks.count(block) != 0;
}

extern "C" void GameDebugReport(const char*, int, const char*, ...) { assert(false); }
extern "C" void CheckDvdErrors(DvdErrorScreen*, bool) { assert(false); }
extern "C" void DCFlushRange(void*, u32) {}
extern "C" void DCInvalidateRange(void*, u32) {}

extern "C" s32 DVDConvertPathToEntrynum(const char* name) {
    for (size_t i = 0; i < disc.size(); ++i) {
        if (disc[i].name == name) {
            return i;
        }
    }
    return -1;
}

void addFile(const char* path, const void* data, u32 size) {
    assert(DVDConvertPathToEntrynum(path) == -1);
    const u8* bytes = static_cast<const u8*>(data);
    disc.push_back({path, std::vector<u8>(bytes, bytes + size)});
}

BOOL DVDOpen(const char* path, DVDFileInfo* info) {
    s32 number = DVDConvertPathToEntrynum(path);
    if (number == -1) {
        return FALSE;
    }
    info->startAddr = number;
    info->length = disc[number].data.size();
    info->cb.state = DVD_STATE_END;
    return TRUE;
}

BOOL DVDClose(DVDFileInfo*) { return TRUE; }
s32 DVDGetCommandBlockStatus(const DVDCommandBlock* block) { return block->state; }
BOOL DVDCancelAsync(DVDCommandBlock*, DVDCBCallback) { assert(false); }
BOOL DVDSeekAsyncPrio(DVDFileInfo*, s32, DVDCallback, s32) { assert(false); }
BOOL DVDChangeDir(char* path) { return std::strcmp(path, "../..") == 0; }

BOOL DVDReadAsyncPrio(DVDFileInfo* info, void* dest, s32 length, s32 offset, DVDCallback done, s32 priority) {
    assert(priority == 2 && !(offset % 4) && !(length % 32));
    assert(reinterpret_cast<unsigned long>(dest) % 32 == 0);
    assert(offset >= 0 && length > 0 && static_cast<u32>(offset + length) <= ((info->length + 31) & ~31U));
    const auto& data = disc.at(info->startAddr).data;
    std::memset(dest, 0, length);
    std::memcpy(dest, data.data() + offset, std::min<size_t>(length, data.size() - offset));
    done(length, info);
    return TRUE;
}

void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, unsigned long source,
                    unsigned long dest, u32 size, ARQCallback done) {
    assert(!owner && !priority && (type == ARQ_TO_ARAM || type == ARQ_FROM_ARAM));
    unsigned long addr = type == ARQ_FROM_ARAM ? source : dest;
    assert(addr >= 0xA04000 && addr + size <= 0x1000000);
    u8* slot = aram + (addr - 0xA04000);
    if (type == ARQ_FROM_ARAM) {
        std::memcpy(reinterpret_cast<void*>(dest), slot, size);
    } else {
        std::memcpy(slot, reinterpret_cast<const void*>(source), size);
    }
    done(request);
}

// A callback schedules the next request. Run it after the current call returns.
struct Thread {
    OSThread* thread;
    OSThreadEntry entry;
    void* arg;
    void run() {
        assert(entry);
        Thread pending = *this;
        *this = {};
        assert(pending.entry(pending.arg) == nullptr);
    }
};
static Thread worker, decoder;

BOOL OSCreateThread(OSThread* thread, OSThreadEntry entry, void* arg, void* stack,
                    u32 size, s32 priority, u16 attributes) {
    assert(size == 4096 && attributes == 1);
    if (priority == 31) {
        DecodeQueue* queue = static_cast<DecodeQueue*>(arg);
        assert(&queue->thread == thread && stack == queue->stack + size && !decoder.entry);
        decoder = {thread, entry, arg};
    } else {
        LoadQueue* queue = static_cast<LoadQueue*>(arg);
        assert(priority == 4 && (queue->active == 0 || queue->active == 1));
        assert(&queue->threads[queue->active] == thread && stack == queue->stacks[queue->active] + size);
        assert(!worker.entry);
        worker = {thread, entry, arg};
    }
    return TRUE;
}

s32 OSResumeThread(OSThread* thread) {
    assert(thread == worker.thread || thread == decoder.thread);
    return 0;
}

void runQueue() {
    int limit = 256;
    while (worker.entry) {
        assert(--limit >= 0);
        worker.run();
    }
}

void runDecoder() {
    DecodeQueue* queue = gLoadQueue->decoder;
    for (s32 i = queue->index; i < queue->count; ++i) {
        assert(queue->files[i]->ready);
    }
    decoder.run();
}

s32 OSSuspendThread(OSThread*) { assert(false); }
OSThread* OSGetCurrentThread() { assert(false); }
BOOL OSDisableInterrupts() { assert(false); }
BOOL OSRestoreInterrupts(BOOL) { assert(false); }
void OSCreateAlarm(OSAlarm*) { assert(false); }
void OSSetAlarm(OSAlarm*, OSTime, OSAlarmHandler) { assert(false); }

void checkFileSystem() {
    assert(blocks.empty() && !worker.entry && !decoder.entry);
    assert(!gLoadQueue->Busy());
}

static struct FileSystem {
    FileManager files;

    FileSystem() {
        for (int i = 0; i < 256; ++i) {
            __lower_map[i] = i >= 'A' && i <= 'Z' ? i + 32 : i;
        }
        gLoadQueue->Start();
    }

    ~FileSystem() {
        checkFileSystem();
        delete gLoadQueue;
        delete gArchives;
        delete gAramCache;
        assert(!gLoadQueue && !gArchives && !gAramCache);
    }
} systemFiles;
