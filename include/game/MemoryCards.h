#ifndef GAME_MEMORYCARDS_H
#define GAME_MEMORYCARDS_H

#include "dolphin/types.h"

namespace MemoryCards {
typedef void (*Callback)(s32 channel, s32 result);

// Dolphin CARDStat. CARDGetStatus computes the image offsets from iconAddr
// and the format bits, independently of the two comment strings.
struct Status {
    char fileName[32];
    u32 length;
    u32 time;
    u8 gameName[4];
    u8 company[2];
    u8 bannerFormat;
    u32 iconAddr;
    u16 iconFormat;
    u16 iconSpeed;
    u32 commentAddr;
    u32 offsetBanner;
    u32 offsetBannerTlut;
    u32 offsetIcon[8];
    u32 offsetIconTlut;
    u32 offsetData;
};

struct FileInfo {
    s32 channel;
    s32 fileNo;
    s32 offset;
    s32 length;
    u16 block;
};

struct Channel {
    Channel();

    FileInfo file;
    s32 result;
    s32 memorySize;
    s32 sectorSize;
    s32 freeBytes;
    s32 freeFiles;
    s32 fileNo;
    s32 writeOffset;
    s32 readOffset;
    bool present;
    bool open;
};

struct Manager {
    Manager();
    virtual ~Manager();

    u8 prefix[0x20 - 4];
    u8 workArea[2][0xA000];
    Channel channels[2];
    u8 padding[0x10];
    Channel probes[2];
    u8 tail[0x10];
};

extern "C" {
bool ProbeMemoryCardChannel(Manager*, Channel*, s32 channel);
bool ProbeMemoryCards(Manager*);
bool DetectMemoryCardChanges(Manager*, u16* changes, u16* changedChannels);
bool MountMemoryCardAsync(Manager*, s32 channel, Callback detach, Callback done);
bool CheckMemoryCardAsync(Manager*, s32 channel, Callback done);
bool FormatMemoryCardAsync(Manager*, s32 channel, Callback done);
bool QueryMemoryCardFreeSpace(Manager*, s32 channel);
bool IsMemoryCardSpaceInsufficient(const Manager*, s32 channel, s32 required);
bool IsMemoryCardFileLimitExceeded(const Manager*, s32 channel, s32 required);
bool OpenMemoryCardFile(Manager*, s32 channel, const char* name);
bool CloseMemoryCardFile(Manager*, s32 channel);
bool CreateMemoryCardFileAsync(Manager*, s32 channel, const char* name, u32 size, Callback done);
void MarkCreatedCardFileOpen(Manager*, s32 channel);
bool WriteMemoryCardFileAsync(Manager*, s32 channel, const void* buffer, s32 size, Callback done);
bool ReadMemoryCardFileAsync(Manager*, s32 channel, void* buffer, s32 size, Callback done);
bool SetMemoryCardFileAttributesAsync(Manager*, s32 channel, u8 attributes, Callback done);
bool SetMemoryCardFileStatusAsync(Manager*, s32 channel, Status status, Callback done);
bool HasMemoryCardFileBanner(Manager*, s32 channel);
bool PollMemoryCardOperation(Manager*, s32 channel);
bool UnmountMemoryCard(Manager*, s32 channel);
}
} // namespace MemoryCards

#endif
