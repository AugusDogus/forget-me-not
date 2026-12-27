#ifndef GAME_DECODE_QUEUE_H
#define GAME_DECODE_QUEUE_H

#include "game/FileBuffer.h"
#include "dolphin/thread.h"

struct DecodeCallback {
    virtual ~DecodeCallback() {}
    virtual void Decoded() = 0;
};

struct DecodeQueue {
    DecodeQueue();
    virtual ~DecodeQueue();
    void Reset();
    void Enqueue(FileBuffer* file);
    void Start();
    void Notify(DecodeCallback* handler, FileBuffer* file);
    void StartThread();
    static void* Run(void* arg);
    static void Wake(OSAlarm* alarm, OSContext*);
    void Sleep(OSTime ticks);

    s32 index;
    s32 count;
    FileBuffer* files[256];
    DecodeCallback* callback;
    FileBuffer* pending;
    volatile bool busy;
    OSThread thread;
    u8 stack[4096];
};

#endif
