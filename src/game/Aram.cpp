#include "game/Aram.h"
#include "dolphin/dvd.h"

extern "C" {
#ifdef AWL_HOST
void AWLHostPoll();
#endif
void DCInvalidateRange(void* address, u32 length);
s32 DVDConvertPathToEntrynum(const char* name);
char* strcpy(char* dst, const char* src);
int strcmp(const char* a, const char* b);
}

AramCache* gAramCache;

AramCache::AramCache() : Singleton(this) {
    count = 0;
    start = 0xA04000;
    cursor = start;
}

AramCache::~AramCache() {}

bool AramCache::Reserve(const char* path, s32 size) {
    if (size < 0) {
        return false;
    }
    if (count >= 128) {
        return false;
    }
    if (cursor + size > 0x1000000) {
        return false;
    }
    AramEntry* item = &entries[count++];
    item->start = cursor;
    item->size = size;
    item->entry = DVDConvertPathToEntrynum(path);
    // Retail callers supply paths that fit in the 256-byte entry name.
    strcpy(item->path, path);
    item->alternate = -1;
    item->state = 0;
    cursor += size;
    return true;
}

AramEntry* AramCache::Find(const char* path) {
    s32 number = DVDConvertPathToEntrynum(path);
    for (u32 i = 0; i < count; ++i) {
        AramEntry* item = &entries[i];
        switch (item->state) {
        case 0: break;
        default: continue;
        }
        if (item->alternate != -1 && item->alternate == number) {
            return item;
        }
        if (item->entry != -1) {
            if (item->entry == number) {
                return item;
            }
        } else if (!strcmp(item->path, path)) {
            return item;
        }
    }
    return 0;
}

bool AramCache::SetAlias(const char* path, const char* alternate) {
    AramEntry* item = Find(path);
    if (!item) {
        return false;
    }
    item->alternate = DVDConvertPathToEntrynum(alternate);
    return true;
}

bool AramCache::IsAlias(const char* path, const char* alternate) {
    AramEntry* item = Find(path);
    if (item == 0) {
        return false;
    }
    return (u8)(DVDConvertPathToEntrynum(alternate) == item->alternate);
}

AramFile::AramFile(const char* path) {
    callback = 0;
    open = false;
    entry = 0;
    if (path) {
        Open(path);
    }
}

AramFile::~AramFile() {
    Close();
}

bool AramFile::Open(const char* path) {
    if (!Close()) {
        return false;
    }
    entry = AramCache::Instance()->Find(path);
    if (entry) {
        open = true;
    } else {
        open = false;
    }
    return open;
}

bool AramFile::Close() {
    return true;
}

u32 AramFile::Size() {
    return !entry ? 0 : entry->size;
}

inline void AramFile::StartRead(void* dest, u32 size, s32 pos) {
    buffer = dest;
    length = size;
    offset = pos;
    DCInvalidateRange(dest, size);
    busy = true;
    transfer.file = this;
    ARQPostRequest(&transfer.request, 0, ARQ_FROM_ARAM, 0, entry->start + pos,
                   reinterpret_cast<unsigned long>(buffer), length, Complete);
}

s32 AramFile::Read(void* dest, u32 size, s32 pos) {
    if (!open) {
        return -1;
    }
    StartRead(dest, size, pos);
    while (Busy()) {}
    return length;
}

bool AramFile::ReadAsync(void* dest, u32 size, s32 pos) {
    if (!open) {
        return false;
    }
    StartRead(dest, size, pos);
    return true;
}

bool AramFile::WriteAsync(void* src, u32 size, s32 pos) {
    if (!open) {
        return false;
    }
    buffer = src;
    length = size;
    offset = pos;
    busy = true;
    transfer.file = this;
    ARQPostRequest(&transfer.request, 0, ARQ_TO_ARAM, 0, reinterpret_cast<unsigned long>(buffer),
                   entry->start + pos, length, Complete);
    return true;
}

bool AramFile::Busy() {
#ifdef AWL_HOST
    if (busy) AWLHostPoll();
#endif
    return busy;
}

void AramFile::Complete(ARQRequest* request) {
    AramFile* file = reinterpret_cast<AramTransfer*>(request)->file;
    file->busy = false;
    if (file->callback) {
        file->callback->Complete(0);
    }
}
