#ifndef GAME_FILE_MANAGER_H
#define GAME_FILE_MANAGER_H

#include "game/Singleton.h"
#include "dolphin/types.h"

struct FileManager;
extern FileManager* gFiles;

struct FileManager : Singleton<FileManager, &gFiles> {
    enum Source { None, Dvd, Aram, Archive, Automatic };

    FileManager();
    virtual ~FileManager();
    // Archive entries are borrowed. Release checks ownership before freeing.
    void* Load(const char* path);
    void Read(const char* path, void* buffer);
    void Release(void* buffer);
    bool Exists(const char* path, Source source = Automatic);
    u32 Size(const char* path);
    Source Locate(const char* path);
    void* Allocate(u32 size, const char* name);
    void* AllocateBlock(u32 size, const char* name);
    bool IsBlock(void* buffer);
};

#endif
