// GameCube ARC, adapted from TwilitRealm/dusklight's Revolution ARC and
// doldecomp/ttyd's header. This version uses the MSL character conversion table.
#include "dolphin/arc.h"
#include "game/Debug.h"

extern "C" u8 __lower_map[256];

static inline int lowercase(int c) {
    return c == -1 ? -1 : __lower_map[(u8)c];
}

static inline BOOL isDirectory(const ARCEntry& entry) {
    return (entry.typeAndName & 0xff000000) == 0 ? FALSE : TRUE;
}

BOOL ARCInitHandle(void* archive, ARCHandle* handle) {
    ARCHeader* header = (ARCHeader*)archive;
    ARCEntry* entries;
    if (header->magic != 0x55aa382d) {
        GameDebugReport("arc.c", 62, "ARCInitHandle: bad archive format");
    }

    handle->archiveStartAddr = archive;
    handle->FSTStart = entries = (ARCEntry*)((u8*)archive + header->fstStart);
    handle->fileStart = (u8*)archive + header->fileStart;
    handle->entryNum = entries[0].nextOrLength;
    handle->FSTStringStart = (char*)&entries[handle->entryNum];
    handle->FSTLength = header->fstSize;
    handle->currDir = 0;
    return TRUE;
}

BOOL ARCFastOpen(ARCHandle* handle, s32 entry, ARCFileInfo* file) {
    ARCEntry* entries = handle->FSTStart;
    if (entry < 0 || (u32)entry >= handle->entryNum || isDirectory(entries[entry])) {
        return FALSE;
    }
    file->handle = handle;
    file->startOffset = entries[entry].parentOrPosition;
    file->length = entries[entry].nextOrLength;
    return TRUE;
}

static inline BOOL isSame(const char* path, const char* name) {
    while (*name != '\0') {
        if (lowercase(*path++) != lowercase(*name++)) {
            return FALSE;
        }
    }
    if (*path == '/' || *path == '\0') {
        return TRUE;
    }
    return FALSE;
}

s32 ARCConvertPathToEntrynum(ARCHandle* handle, const char* path) {
    s32 length;
    u32 i;
    u32 directory = handle->currDir;
    ARCEntry* entries = handle->FSTStart;
    for (;;) {
        if (*path == '\0') {
            return directory;
        } else if (*path == '/') {
            directory = 0;
            ++path;
            continue;
        } else if (*path == '.') {
            if (path[1] == '.') {
                if (path[2] == '/') {
                    directory = entries[directory].parentOrPosition;
                    path += 3;
                    continue;
                } else if (path[2] == '\0') {
                    return entries[directory].parentOrPosition;
                }
            } else if (path[1] == '/') {
                path += 2;
                continue;
            } else if (path[1] == '\0') {
                return directory;
            }
        }

        const char* end = path;
        while (*end != '\0' && *end != '/') {
            ++end;
        }
        BOOL needsDirectory = *end == '\0' ? FALSE : TRUE;
        length = end - path;
        for (i = directory + 1; i < entries[directory].nextOrLength;
             i = isDirectory(entries[i]) ? entries[i].nextOrLength : i + 1) {
            if (isDirectory(entries[i]) == FALSE && needsDirectory == TRUE) {
                continue;
            }
            const char* name = handle->FSTStringStart + (entries[i].typeAndName & 0x00ffffff);
            if (isSame(path, name) == TRUE) {
                goto found;
            }
        }
        return -1;

    found:
        if (!needsDirectory) {
            return i;
        }
        directory = i;
        path += length + 1;
    }
}

void* ARCGetStartAddrInMem(ARCFileInfo* file) {
    return (u8*)file->handle->archiveStartAddr + file->startOffset;
}

u32 ARCGetLength(ARCFileInfo* file) {
    return file->length;
}

BOOL ARCClose(ARCFileInfo*) {
    return TRUE;
}
