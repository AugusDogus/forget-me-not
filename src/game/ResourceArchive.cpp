#include "game/ResourceArchive.h"
#include "game/FileManager.h"

ArchiveManager* gArchives;

bool ResourceDirectory::Open(void* data) {
    buffer = data;
    if (!buffer) {
        handle.entryNum = 0;
        return true;
    }
    if (!ARCInitHandle(buffer, &handle)) {
        buffer = 0;
        handle.entryNum = 0;
        return false;
    }
    return true;
}

void* ResourceDirectory::At(u32 index) {
    if (!buffer) {
        return 0;
    }
    ARCFileInfo file;
    ARCFastOpen(&handle, index, &file);
    void* result = ARCGetStartAddrInMem(&file);
    ARCClose(&file);
    return result;
}

u32 ResourceDirectory::Size(u32 index) {
    if (!buffer) {
        return 0;
    }
    ARCFileInfo file;
    ARCFastOpen(&handle, index, &file);
    u32 length = ARCGetLength(&file);
    ARCClose(&file);
    return length;
}

void* ResourceDirectory::Address(s32 index) {
    if (!buffer) {
        return 0;
    }
    ARCFileInfo file;
    ARCFastOpen(&handle, index, &file);
    void* result = ARCGetStartAddrInMem(&file);
    ARCClose(&file);
    return result;
}

bool ResourceArchive::Open(void* data) {
    Close();
    return ResourceDirectory::Open(data);
}

bool ResourceArchive::Load(const char* path) {
    FileManager* files = FileManager::Instance();
    if ((s32)files->Size(path) > 0) {
        owned = files->Load(path);
        return ResourceDirectory::Open(owned);
    }
    ResourceDirectory::Open(0);
    return false;
}

void ResourceArchive::Close() {
    ResourceDirectory::Open(0);
#ifdef AWL_HOST
    // Empty static slots can outlive the file manager.
    if (!owned) return;
#endif
    gFiles->Release(owned);
    owned = 0;
}

ArchiveManager::ArchiveManager() : Singleton(this) {
    for (s32 i = 0; i < 16; ++i) {
        archives[i] = 0;
    }
}

ArchiveManager::~ArchiveManager() {}

bool ArchiveManager::Mount(ResourceDirectory* archive) {
    if (Find(archive) != -1) {
        return false;
    }
    s32 slot = Find(0);
    if (slot == -1) {
        return false;
    }
    archives[slot] = archive;
    return true;
}

s32 ArchiveManager::Unmount(ResourceDirectory* archive) {
    s32 slot = Find(archive);
    if (slot == -1) {
        return 0;
    }
    archives[slot] = 0;
    return slot;
}

s32 ArchiveManager::Find(ResourceDirectory* archive) {
    for (s32 i = 0; i < 16; ++i) {
        if (archives[i] == archive) {
            return i;
        }
    }
    return -1;
}

bool ArchiveManager::Open(const char* path, ARCFileInfo* result) {
    for (s32 i = 0; i < 16; ++i) {
        ResourceDirectory* dir = archives[i];
        if (dir) {
            ARCHandle* handle = dir->Handle();
            if (handle) {
                s32 index = ARCConvertPathToEntrynum(handle, path);
                if (index != -1) {
                    if (result) {
                        ARCFastOpen(handle, index, result);
                    }
                    return true;
                }
            }
        }
    }
    return false;
}

inline bool ResourceDirectory::Contains(void* address) {
    if (!buffer) {
        return false;
    }
    void* start = At(1);
    ARCFileInfo file;
    ARCFastOpen(&handle, handle.entryNum - 1, &file);
    u8* last = static_cast<u8*>(ARCGetStartAddrInMem(&file));
    u32 size = ARCGetLength(&file);
    ARCClose(&file);
    u8* end = last + size;
    if (start <= address && address < end) {
        return true;
    }
    return false;
}

bool ArchiveManager::Contains(void* address) {
    for (s32 i = 0; i < 16; ++i) {
        if (archives[i] && archives[i]->Contains(address)) {
            return true;
        }
    }
    return false;
}
