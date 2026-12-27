#ifndef GAME_LOAD_QUEUE_H
#define GAME_LOAD_QUEUE_H

#include "game/DecodeQueue.h"
#include "game/File.h"

struct LoadRequest : AramCallback, DecodeCallback {
    enum Operation {
        AllocateForward, AllocateBackward, LoadTemporary, ReleaseTemporary,
        Read, Write, WaitForDecode, Mount
    };

    LoadRequest();
    ~LoadRequest();
    bool Execute();
    void Complete(s32 result);
    void Decoded();
    void Allocate();

    Operation op;
    const char* path;
    FileBuffer* file;
    FileManager::Source source;
    ResourceDirectory* archive;
};

struct LoadQueue;
extern LoadQueue* gLoadQueue;

struct LoadQueue : Singleton<LoadQueue, &gLoadQueue> {
    LoadQueue();
    virtual ~LoadQueue();
    void Reset();
    bool Read(const char* path, FileBuffer* dest, FileManager::Source source);
    bool ReadCompressed(const char* path, FileBuffer* dest);
    bool Cache(const char* path, const char* source);
    bool CacheAndRead(const char* path, const char* source, FileBuffer* dest);
    bool Mount(ResourceDirectory* archive, FileBuffer* file);
    void Start();
    bool Busy();
    void Wait();
    void Execute();
    void AllocateBuffers();
    void Sleep(OSTime ticks);
    void Complete(s32 result, LoadRequest* request);
    void Resume();
    static void* Run(void* arg);

    LoadRequest& Next() { return requests[count++]; }
    bool QueueRead(const char* path, FileBuffer* dest, FileManager::Source source, LoadRequest::Operation op);
    bool QueueWrite(const char* path, FileBuffer* dest, const char* source);

    File file;
    DecodeQueue* decoder;
    bool useBlock;
    s32 index;
    s32 count;
    LoadRequest requests[256];
    s32 temporaryCount;
    FileBuffer temporary[256];
    volatile bool decoding;
    s32 active;
    OSThread threads[2];
    u8 stacks[2][4096];
};

#endif
