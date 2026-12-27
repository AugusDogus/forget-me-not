#pragma once

#include "bytes.h"
#include "dolphin/dvd.h"

namespace awl {
class Disc;

namespace dvd {
// The disc must outlive the game and any requests it submits.
void mount(const Disc& disc);
Bytes bytes();
Bytes bytes(std::size_t offset, std::size_t length);
void pump();
} // namespace dvd
} // namespace awl

// The game also declares these SDK entry points locally.
extern "C" {
s32 DVDConvertPathToEntrynum(const char* path);
BOOL DVDFastOpen(s32 entry, DVDFileInfo* file);
s32 DVDReadPrio(DVDFileInfo* file, void* dest, s32 length, s32 offset, s32 priority);
s32 DVDSeekPrio(DVDFileInfo* file, s32 offset, s32 priority);
s32 DVDGetTransferredSize(DVDFileInfo* file);
s32 DVDCancel(DVDCommandBlock* block);
BOOL DVDPrepareStreamAsync(DVDFileInfo* file, u32 length, u32 offset, DVDCallback callback);
BOOL DVDGetStreamErrorStatusAsync(DVDCommandBlock* block, DVDCBCallback callback);
BOOL DVDCancelStreamAsync(DVDCommandBlock* block, DVDCBCallback callback);

struct DVDDir {
    u32 entryNum, location, next;
};

struct DVDDirEntry {
    u32 entryNum;
    BOOL isDir;
    char* name;
};

BOOL DVDGetCurrentDir(char* path, u32 size);
BOOL DVDFastOpenDir(s32 entry, DVDDir* dir);
BOOL DVDOpenDir(const char* path, DVDDir* dir);
BOOL DVDReadDir(DVDDir* dir, DVDDirEntry* entry);
void DVDRewindDir(DVDDir* dir);
BOOL DVDCloseDir(DVDDir* dir);
}
