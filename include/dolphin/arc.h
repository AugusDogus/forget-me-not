#ifndef DOLPHIN_ARC_H
#define DOLPHIN_ARC_H

#include "dolphin/types.h"

struct ARCHeader {
    u32 magic;
    s32 fstStart;
    u32 fstSize;
    s32 fileStart;
    s32 reserved[4];
};

struct ARCEntry {
    u32 typeAndName;
    u32 parentOrPosition;
    u32 nextOrLength;
};

struct ARCHandle {
    void* archiveStartAddr;
    ARCEntry* FSTStart;
    void* fileStart;
    u32 entryNum;
    char* FSTStringStart;
    u32 FSTLength;
    u32 currDir;
};

struct ARCFileInfo {
    ARCHandle* handle;
    u32 startOffset;
    u32 length;
};

extern "C" {
BOOL ARCInitHandle(void* archive, ARCHandle* handle);
BOOL ARCFastOpen(ARCHandle* handle, s32 entry, ARCFileInfo* file);
s32 ARCConvertPathToEntrynum(ARCHandle* handle, const char* path);
void* ARCGetStartAddrInMem(ARCFileInfo* file);
u32 ARCGetLength(ARCFileInfo* file);
BOOL ARCClose(ARCFileInfo* file);
}

#endif
