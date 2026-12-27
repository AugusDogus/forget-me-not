#ifndef GAME_FILE_H
#define GAME_FILE_H

#include "game/Dvd.h"
#include "game/Aram.h"
#include "game/FileManager.h"
#include "game/ResourceArchive.h"

struct File : DvdCallback, AramCallback {
    File(const char* path);
    ~File();
    bool Open(const char* path, FileManager::Source kind = FileManager::Automatic);
    bool Close();
    s32 Read(void* dest);
    bool ReadAsync(void* dest);
    bool WriteAsync(void* src);
    u32 Size();
#ifdef AWL_HOST
    u32 DataSize();
#endif

    bool Complete(DvdFile* file, s32 result, DvdCommand command);
    void Complete(s32 result);

    bool Borrowed() {
        switch (source) {
        default:
        case FileManager::None: break;
        case FileManager::Dvd: return false;
        case FileManager::Aram: return false;
        case FileManager::Archive: return true;
        }
        return false;
    }

    void* Address() {
        switch (source) {
        default:
        case FileManager::None: break;
        case FileManager::Dvd: return 0;
        case FileManager::Aram: return 0;
        case FileManager::Archive: return ARCGetStartAddrInMem(&archive);
        }
        return 0;
    }

    FileManager::Source source;
    DvdFile dvd;
    AramFile aram;
    ARCFileInfo archive;
    AramCallback* callback;
};

#endif
