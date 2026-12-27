#include "game/LoadQueue.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "data/files.h"
extern "C" void AWLHostPoll();
#endif

LoadQueue* gLoadQueue;

LoadRequest::LoadRequest() {}

LoadRequest::~LoadRequest() {}

inline void LoadRequest::Allocate() {
    File temp(0);
#ifdef AWL_HOST
    temp.Open(path, source);
#else
    temp.Open(path);
#endif
    u32 size = temp.Size();
    temp.Close();
    file->buffer = !file->useBlock ? gFiles->Allocate(size, path) : gFiles->AllocateBlock(size, path);
}

bool LoadRequest::Execute() {
    LoadQueue* queue = gLoadQueue;
    File* stream = &queue->file;
#ifndef AWL_HOST
    FileManager* files = gFiles;
#endif
    switch (op) {
    case AllocateForward:
        return false;
    case AllocateBackward:
        return false;
    case LoadTemporary:
#ifndef AWL_HOST
        if (files->Locate(path) == FileManager::Archive) {
            source = FileManager::Archive;
            file->Load(path);
            return false;
        }
#endif
        // Host archive members already contain widened pointers. Cache the
        // original DVD bytes so they still fit their reserved ARAM slots.
        source = FileManager::Dvd;
        Allocate();
        stream->callback = this;
        stream->Open(path, source);
        stream->ReadAsync(file->buffer);
        return true;
    case ReleaseTemporary:
        file->Release();
        return false;
    case Read:
        stream->callback = this;
        stream->Open(path, source);
        stream->ReadAsync(file->buffer);
        return true;
    case Write: {
#ifdef AWL_HOST
        // The ARAM slot can hold the largest of several source files. Only
        // transfer the preceding read's bytes, never the entire reservation.
        u32 bytes = stream->DataSize();
#endif
        stream->callback = this;
        stream->Open(path, FileManager::Aram);
#ifdef AWL_HOST
        stream->aram.callback = stream;
        return stream->aram.WriteAsync(file->buffer, bytes, 0);
#else
        stream->WriteAsync(file->buffer);
        return true;
#endif
    }
    case WaitForDecode:
        if (file->decoded) {
            return false;
        }
        queue->decoder->Notify(this, file);
        return true;
    case Mount:
        archive->Open(file->buffer);
        gArchives->Mount(archive);
        return false;
    }
    return false;
}

void LoadRequest::Complete(s32 result) {
    gLoadQueue->Complete(result, this);
}

void LoadRequest::Decoded() {
    gLoadQueue->Complete(0, this);
}

LoadQueue::LoadQueue() : Singleton(this), file(0) {
    decoder = new ("FileQueue.cpp", 203) DecodeQueue;
    useBlock = true;
    Reset();
}

LoadQueue::~LoadQueue() {
    while (Busy()) {}
    delete decoder;
}

void LoadQueue::Reset() {
    count = 0;
    temporaryCount = 0;
    decoder->Reset();
}

inline bool LoadQueue::QueueRead(const char* path, FileBuffer* dest, FileManager::Source source,
                                LoadRequest::Operation op) {
    if (!gFiles->Exists(path)) {
        return false;
    }
    LoadRequest& allocate = Next();
    allocate.op = op;
    allocate.file = dest;
    allocate.path = path;
#ifdef AWL_HOST
    allocate.source = source;
#endif
    LoadRequest& read = Next();
    read.op = LoadRequest::Read;
    read.file = dest;
    read.path = path;
    read.source = source;
    return true;
}

bool LoadQueue::Read(const char* path, FileBuffer* dest, FileManager::Source source) {
    return QueueRead(path, dest, source, LoadRequest::AllocateForward);
}

bool LoadQueue::ReadCompressed(const char* path, FileBuffer* dest) {
    if (!QueueRead(path, dest, FileManager::Dvd, LoadRequest::AllocateBackward)) {
        return false;
    }
    dest->ready = 0;
    decoder->Enqueue(dest);
    return true;
}

inline bool LoadQueue::QueueWrite(const char* path, FileBuffer* dest, const char* source) {
    if (!gFiles->Exists(path)) {
        return false;
    }
    LoadRequest& write = Next();
    write.op = LoadRequest::Write;
    write.file = dest;
    write.path = path;
    write.source = FileManager::Automatic;
    gAramCache->SetAlias(path, source);
    return true;
}

bool LoadQueue::Cache(const char* path, const char* source) {
    FileManager* files = FileManager::Instance();
    AramCache* cache = AramCache::Instance();
    if (!files->Exists(source, FileManager::Dvd)) {
        return false;
    }
    if (!files->Exists(path)) {
        return false;
    }
    if (cache->IsAlias(path, source)) {
        return false;
    }
    FileBuffer* dest = &temporary[temporaryCount++];
    dest->Reset();
    LoadRequest& load = Next();
    load.op = LoadRequest::LoadTemporary;
    load.file = dest;
    load.path = source;
    dest->useBlock = useBlock;
    QueueWrite(path, dest, source);
    LoadRequest& release = Next();
    release.op = LoadRequest::ReleaseTemporary;
    release.file = dest;
    return true;
}

bool LoadQueue::CacheAndRead(const char* path, const char* source, FileBuffer* dest) {
    FileManager* files = FileManager::Instance();
    AramCache* cache = AramCache::Instance();
    if (!files->Exists(source, FileManager::Dvd)) {
        return false;
    }
    if (!files->Exists(path)) {
        return false;
    }
    if (!cache->IsAlias(path, source)) {
        Read(source, dest, FileManager::Dvd);
        QueueWrite(path, dest, source);
    } else {
        Read(path, dest, FileManager::Automatic);
    }
    return true;
}

bool LoadQueue::Mount(ResourceDirectory* archive, FileBuffer* file) {
    LoadRequest& request = Next();
    request.op = LoadRequest::Mount;
    request.archive = archive;
    request.file = file;
    return true;
}

void LoadQueue::Start() {
    AllocateBuffers();
    decoding = true;
    if (decoding) {
        decoder->Start();
    }
    index = 0;
    active = 0;
    Execute();
}

bool LoadQueue::Busy() {
#ifdef AWL_HOST
    AWLHostPoll();
#endif
    if (decoding && decoder->busy) {
        return true;
    }
    return index < count;
}

void LoadQueue::Wait() {
    Start();
    while (Busy()) {
#ifdef AWL_HOST
        u32 busClock = __OSBusClock;
#else
        u32 busClock = *reinterpret_cast<volatile u32*>(0x800000F8);
#endif
        Sleep(((busClock / 4) / 1000) * 16);
        CheckDvdErrors(gDvdErrorScreen, true);
    }
}

void LoadQueue::Execute() {
    while (index < count) {
        if (requests[index].Execute()) {
            break;
        }
        ++index;
    }
}

void LoadQueue::AllocateBuffers() {
    // Compressed inputs are allocated last, in reverse order.
    s32 i;
    for (i = 0; i < count; ++i) {
        LoadRequest& request = requests[i];
        switch (request.op) {
        case LoadRequest::AllocateForward:
            request.Allocate();
            break;
        default: break;
        }
    }
    for (i = count - 1; i >= 0; --i) {
        LoadRequest& request = requests[i];
        switch (request.op) {
        case LoadRequest::AllocateBackward:
            request.Allocate();
            break;
        default: break;
        }
    }
}

void LoadQueue::Sleep(OSTime ticks) {
    if (decoding) {
        decoder->Sleep(ticks);
    }
}

void LoadQueue::Complete(s32 result, LoadRequest* request) {
    if (result >= 0) {
        switch (request->op) {
        case LoadRequest::Read:
#ifdef AWL_HOST
            // CacheAndRead writes the original bytes to ARAM before widening
            // any pointer fields. Plain reads can be converted immediately.
            if (index + 1 < count && requests[index + 1].op == LoadRequest::Write) break;
            request->file->buffer = awl::data::convertFile(request->file->buffer, file.DataSize(),
                                                          request->path, request->file->useBlock);
#endif
            request->file->ready = 1;
            break;
#ifdef AWL_HOST
        case LoadRequest::Write:
            if (index && requests[index - 1].op == LoadRequest::Read) {
                request->file->buffer = awl::data::convertFile(request->file->buffer, file.aram.length,
                                                              requests[index - 1].path, request->file->useBlock);
                request->file->ready = 1;
            }
            break;
#endif
        default: break;
        }
        ++index;
        Resume();
    }
}

void LoadQueue::Resume() {
    // Never resume a completion callback on its own stack.
    active = 1 - active;
    OSCreateThread(&threads[active], Run, this, stacks[active] + 4096, 4096, 4, 1);
    OSResumeThread(&threads[active]);
}

void* LoadQueue::Run(void* arg) {
    LoadQueue* queue = static_cast<LoadQueue*>(arg);
    queue->Execute();
    return 0;
}
