#ifndef GAME_RESOURCE_ARCHIVE_H
#define GAME_RESOURCE_ARCHIVE_H

#include "game/Singleton.h"
#include "dolphin/arc.h"

struct ResourceDirectory {
    ARCHandle handle;
    void* buffer;

    ResourceDirectory() { Open(0); }
    virtual ~ResourceDirectory() {}
    virtual bool Open(void* data);
    void* At(u32 index);
    u32 Size(u32 index);
    void* Address(s32 index);
    bool Contains(void* address);

    ARCHandle* Handle() {
        return !buffer ? 0 : &handle;
    }
};

struct ResourceArchive : ResourceDirectory {
    ResourceArchive() : owned(0) {}
    ~ResourceArchive() { Close(); }
    bool Open(void* data);
    bool Load(const char* path);
    void Close();

    void* owned;
};

struct ArchiveManager;
extern ArchiveManager* gArchives;

struct ArchiveManager : Singleton<ArchiveManager, &gArchives> {
    ArchiveManager();
    virtual ~ArchiveManager();
    bool Mount(ResourceDirectory* archive);
    s32 Unmount(ResourceDirectory* archive);
    s32 Find(ResourceDirectory* archive);
    bool Open(const char* path, ARCFileInfo* result);
    bool Contains(void* address);

    ResourceDirectory* archives[16];
};

#endif
