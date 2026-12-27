#ifndef GAME_ARAM_H
#define GAME_ARAM_H

#include "game/Singleton.h"
#include "dolphin/arq.h"

struct AramEntry {
    u32 start;
    u32 size;
    s32 entry;
    char path[256];
    s32 alternate;
    s32 state;
};

struct AramCache;
extern AramCache* gAramCache;

struct AramCache : Singleton<AramCache, &gAramCache> {
    AramCache();
    virtual ~AramCache();
    bool Reserve(const char* path, s32 size);
    AramEntry* Find(const char* path);
    bool SetAlias(const char* path, const char* alternate);
    bool IsAlias(const char* path, const char* alternate);

    u32 count;
    u32 start;
    u32 cursor;
    AramEntry entries[128];
};

struct AramCallback {
    virtual ~AramCallback() {}
    virtual void Complete(s32 result) = 0;
};

struct AramFile;

struct AramTransfer {
    ARQRequest request;
    AramFile* file;
};

struct AramFile {
    AramFile(const char* path);
    virtual ~AramFile();
    bool Open(const char* path);
    bool Close();
    u32 Size();
    s32 Read(void* dest, u32 size, s32 offset);
    bool ReadAsync(void* dest, u32 size, s32 offset);
    bool WriteAsync(void* src, u32 size, s32 offset);
    bool Busy();
    static void Complete(ARQRequest* request);
    void StartRead(void* dest, u32 size, s32 pos);

    AramTransfer transfer;
    void* buffer;
    u32 length;
    s32 offset;
    AramEntry* entry;
    bool open;
    AramCallback* callback;
    volatile bool busy;
};

#endif
