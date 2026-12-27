#include "game/DecodeQueue.h"
#include "game/Clz.h"

#ifdef AWL_HOST
#include "data/files.h"
extern "C" void AWLHostPoll();
#endif

extern "C" void DCFlushRange(void* data, u32 size);

DecodeQueue::DecodeQueue() {}

DecodeQueue::~DecodeQueue() {}

void DecodeQueue::Reset() {
    count = 0;
}

void DecodeQueue::Enqueue(FileBuffer* file) {
    file->decoded = 0;
    files[count++] = file;
}

void DecodeQueue::Start() {
    if (!count) {
        busy = false;
    } else {
        busy = true;
        index = 0;
        callback = 0;
        StartThread();
    }
}

void DecodeQueue::Notify(DecodeCallback* handler, FileBuffer* file) {
    callback = handler;
    pending = file;
}

void DecodeQueue::StartThread() {
    OSCreateThread(&thread, Run, this, stack + sizeof(stack), sizeof(stack), 31, 1);
    OSResumeThread(&thread);
}

static inline void Decode(FileBuffer* file) {
    FileManager* files = gFiles;
    void* source = file->buffer;
    u32 size = ClzSize(source);
    void* dest = !file->useBlock ? files->AllocateBlock(size, "DecodeQueue::decode()")
                                 : files->Allocate(size, "DecodeQueue::decode()");
    DecodeClz(dest, source);
#ifdef AWL_HOST
    dest = awl::data::convertFile(dest, size, "DecodeQueue::decode()", !file->useBlock);
#endif
    DCFlushRange(dest, size);
    file->Release();
    file->buffer = dest;
    file->decoded = 1;
}

void* DecodeQueue::Run(void* arg) {
    DecodeQueue* queue = static_cast<DecodeQueue*>(arg);
    while (queue->index < queue->count) {
        FileBuffer* file = queue->files[queue->index];
        if (!file->ready) {
#ifdef AWL_HOST
            AWLHostPoll();
#endif
            continue;
        }
        Decode(file);
        ++queue->index;

        DecodeCallback* handler = queue->callback;
        if (handler && queue->pending->decoded) {
            queue->callback = 0;
            handler->Decoded();
        }
    }
    queue->busy = false;
    return 0;
}

struct SleepAlarm : OSAlarm {
    OSThread* thread;
};

void DecodeQueue::Wake(OSAlarm* alarm, OSContext*) {
    OSResumeThread(static_cast<SleepAlarm*>(alarm)->thread);
}

void DecodeQueue::Sleep(OSTime ticks) {
    if (busy) {
        SleepAlarm alarm;
        OSCreateAlarm(&alarm);
        alarm.thread = OSGetCurrentThread();
        int enabled = OSDisableInterrupts() != 0;
        OSSetAlarm(&alarm, ticks, Wake);
        OSSuspendThread(alarm.thread);
        OSRestoreInterrupts(enabled);
    }
}
