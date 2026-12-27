#include "game/LoadQueue.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "data/files.h"
extern "C" BOOL DVDFastOpen(s32 entry, DVDFileInfo* file);
#endif

extern "C" void* memcpy(void* dst, const void* src, size_t length);
extern "C" bool IsAddressInLowArenaBlock(void* block, void* address);

FileManager* gFiles;
char fileSource[] = "File.cpp";

File::File(const char* path) : dvd(0, 2), aram(0) {
    callback = 0;
    source = FileManager::None;
    if (path) {
        Open(path);
    }
}

File::~File() {
    Close();
}

bool File::Open(const char* path, FileManager::Source kind) {
    if (kind == FileManager::Automatic) {
        source = gFiles->Locate(path);
    } else {
        source = kind;
    }
    switch (source) {
    default:
    case FileManager::None: break;
    case FileManager::Dvd: return dvd.Open(const_cast<char*>(path));
    case FileManager::Aram: return aram.Open(path);
    case FileManager::Archive: return gArchives->Open(path, &archive);
    }
    return false;
}

bool File::Close() {
    switch (source) {
    default:
    case FileManager::None: break;
    case FileManager::Dvd: return dvd.Close();
    case FileManager::Aram: return aram.Close();
    case FileManager::Archive: return ARCClose(&archive) != 0;
    }
    return false;
}

s32 File::Read(void* dest) {
    u32 length = Size();
    switch (source) {
    default:
    case FileManager::None: break;
    case FileManager::Dvd: return dvd.Read(dest, length, 0);
    case FileManager::Aram: return aram.Read(dest, length, 0);
    case FileManager::Archive:
        memcpy(dest, ARCGetStartAddrInMem(&archive), length);
        return length;
    }
    return 0;
}

bool File::ReadAsync(void* dest) {
    u32 length = Size();
    switch (source) {
    default:
    case FileManager::None: break;
    case FileManager::Dvd:
        dvd.SetCallback(this);
        return dvd.ReadAsync(dest, length, 0);
    case FileManager::Aram:
        aram.callback = this;
        return aram.ReadAsync(dest, length, 0);
    case FileManager::Archive: return false;
    }
    return false;
}

bool File::WriteAsync(void* src) {
    u32 length = Size();
    aram.callback = this;
    return aram.WriteAsync(src, length, 0);
}

u32 File::Size() {
    switch (source) {
    default:
    case FileManager::None: break;
    case FileManager::Dvd: return dvd.Size();
    case FileManager::Aram: return aram.Size();
    case FileManager::Archive: return ARCGetLength(&archive);
    }
    return 0;
}

#ifdef AWL_HOST
u32 File::DataSize() {
    if (source == FileManager::Dvd) return dvd.DataSize();
    // A cache slot is reserved for the largest possible source. Its alias
    // identifies the actual file, which can be shorter than the reservation.
    if (source == FileManager::Aram && aram.entry && aram.entry->alternate >= 0) {
        DVDFileInfo original = {};
        if (DVDFastOpen(aram.entry->alternate, &original)) {
            const u32 length = original.length;
            DVDClose(&original);
            if (length <= aram.Size()) return length;
        }
    }
    return Size();
}
#endif

bool File::Complete(DvdFile*, s32 result, DvdCommand) {
    if (callback) {
        callback->Complete(result);
    }
    return false;
}

void File::Complete(s32 result) {
    if (callback) {
        callback->Complete(result);
    }
}

FileManager::FileManager() : Singleton(this) {
    new (fileSource, 378) LoadQueue;
    new (fileSource, 379) AramCache;
    new (fileSource, 380) ArchiveManager;
}

FileManager::~FileManager() {}

void* FileManager::Load(const char* path) {
    File file(0);
#ifdef AWL_HOST
    if (!file.Open(path)) return 0;
#else
    file.Open(path);
#endif
    void* data;
    if (file.Borrowed()) {
        data = file.Address();
    } else {
        data = Allocate(file.Size(), path);
        file.Read(data);
#ifdef AWL_HOST
        // Mounted archives already contain native records, including their children.
        data = awl::data::convertFile(data, file.DataSize(), path, false);
#endif
    }
    file.Close();
    return data;
}

void FileManager::Read(const char* path, void* buffer) {
    File file(0);
#ifdef AWL_HOST
    if (!file.Open(path)) return;
#else
    file.Open(path);
#endif
    file.Read(buffer);
#ifdef AWL_HOST
    if (!file.Borrowed()) awl::data::convertInPlace(buffer, file.DataSize(), path);
#endif
    file.Close();
}

void FileManager::Release(void* buffer) {
    if (buffer && !gArchives->Contains(buffer)) {
        if (IsBlock(buffer)) {
            ::Release(buffer);
        } else {
            delete[] static_cast<u8*>(buffer);
        }
    }
}

bool FileManager::Exists(const char* path, Source kind) {
    File file(0);
    bool result = true;
    if (!file.Open(path, kind)) {
        result = false;
    }
    file.Close();
    return result;
}

u32 FileManager::Size(const char* path) {
    File file(0);
    if (!file.Open(path)) {
        return 0;
    }
    u32 size = file.Size();
    file.Close();
    return size;
}

FileManager::Source FileManager::Locate(const char* path) {
    if (gArchives->Open(path, 0)) {
        return Archive;
    }
    if (gAramCache->Find(path)) {
        return Aram;
    }
    return Dvd;
}

void* FileManager::Allocate(u32 size, const char* name) {
    return new (name, 0) u8[size];
}

void* FileManager::AllocateBlock(u32 size, const char* name) {
    return ::Allocate(size, name, 0);
}

bool FileManager::IsBlock(void* buffer) {
    return IsAddressInLowArenaBlock(buffer, buffer);
}
