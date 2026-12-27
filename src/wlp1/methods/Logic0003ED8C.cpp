#include "game/MemoryCards.h"

namespace MemoryCards {
enum ProbeResult { FatalError = -128, NoCard = -3, WrongDevice = -2, Busy = -1, Ready = 0 };

extern "C" {
s32 CARDProbeEx(s32, s32*, s32*);
s32 CARDMountAsync(s32, void*, Callback, Callback);
s32 CARDCheckAsync(s32, Callback);
s32 CARDOpen(s32, const char*, FileInfo*);
s32 CARDClose(FileInfo*);
s32 CARDCreateAsync(s32, const char*, u32, FileInfo*, Callback);
s32 CARDWriteAsync(FileInfo*, const void*, s32, s32, Callback);
s32 CARDReadAsync(FileInfo*, void*, s32, s32, Callback);
s32 CARDSetAttributesAsync(s32, s32, u8, Callback);
s32 CARDSetStatusAsync(s32, s32, Status*, Callback);
s32 CARDGetStatus(s32, s32, Status*);
s32 CARDGetResultCode(s32);
s32 CARDUnmount(s32);

extern const u16 cardRemoved;
extern const u16 cardInserted;

bool ProbeMemoryCardChannel(Manager*, Channel* slot, s32 channel) {
    bool complete;
    s32 result = CARDProbeEx(channel, &slot->memorySize, &slot->sectorSize);
    switch (result) {
#ifndef __MWERKS__
    // CARDProbeEx in this SDK only returns the five codes below. Preserve
    // other results from host implementations without changing presence.
    default:
#endif
    case Busy:
        complete = false;
        break;
    case Ready:
        slot->present = true;
        complete = true;
        break;
    case WrongDevice:
    case NoCard:
    case FatalError:
        slot->present = false;
        complete = true;
        break;
    }
    slot->result = result;
    return complete;
}

bool DetectMemoryCardChanges(Manager* cards, u16* changes, u16* changedChannels) {
    Channel* slot;
    Channel* probe;
    *changes = 0;
    *changedChannels = 0;
    bool changed = false;
    for (s32 i = 0; i < 2; ++i) {
        slot = &cards->channels[i];
        probe = &cards->probes[i];
        ProbeMemoryCardChannel(cards, probe, i);
        if (slot->result != probe->result &&
            (probe->result == WrongDevice || slot->result == WrongDevice)) {
            *slot = *probe;
        }
        if (slot->present != probe->present) {
            if (!probe->present) {
                *changes |= cardRemoved;
                *changedChannels |= 1 << i;
                changed = true;
            } else {
                *changes |= cardInserted;
                *changedChannels |= 1 << i;
                changed = true;
            }
            *slot = *probe;
        }
    }
    return changed;
}

bool MountMemoryCardAsync(Manager* cards, s32 channel, Callback detach, Callback done) {
    cards->channels[channel].result =
        CARDMountAsync(channel, cards->workArea[channel], detach, done);
    return !cards->channels[channel].result;
}

bool CheckMemoryCardAsync(Manager* cards, s32 channel, Callback done) {
    cards->channels[channel].result = CARDCheckAsync(channel, done);
    return !cards->channels[channel].result;
}

bool OpenMemoryCardFile(Manager* cards, s32 channel, const char* name) {
    s32 result = CARDOpen(channel, name, &cards->channels[channel].file);
    cards->channels[channel].result = result;
    if (result != Ready) {
        return false;
    }
    cards->channels[channel].open = true;
    cards->channels[channel].fileNo = cards->channels[channel].file.fileNo;
    return true;
}

bool CloseMemoryCardFile(Manager* cards, s32 channel) {
    if (cards->channels[channel].open) {
        s32 result = CARDClose(&cards->channels[channel].file);
        cards->channels[channel].result = result;
        if (result != Ready) {
            return false;
        }
        cards->channels[channel].open = false;
    }
    return true;
}

bool CreateMemoryCardFileAsync(Manager* cards, s32 channel, const char* name, u32 size, Callback done) {
    s32 result = CARDCreateAsync(channel, name, size, &cards->channels[channel].file, done);
    cards->channels[channel].result = result;
    return !result;
}

void MarkCreatedCardFileOpen(Manager* cards, s32 channel) {
    cards->channels[channel].open = true;
    cards->channels[channel].fileNo = cards->channels[channel].file.fileNo;
}

bool WriteMemoryCardFileAsync(Manager* cards, s32 channel, const void* buffer, s32 size, Callback done) {
    cards->channels[channel].result = CARDWriteAsync(&cards->channels[channel].file, buffer, size,
                                                     cards->channels[channel].writeOffset, done);
    return !cards->channels[channel].result;
}

bool ReadMemoryCardFileAsync(Manager* cards, s32 channel, void* buffer, s32 size, Callback done) {
    cards->channels[channel].result = CARDReadAsync(&cards->channels[channel].file, buffer, size,
                                                    cards->channels[channel].readOffset, done);
    return !cards->channels[channel].result;
}

bool SetMemoryCardFileAttributesAsync(Manager* cards, s32 channel, u8 attributes, Callback done) {
    u8 flags = u8(attributes) | 4;
    s32 result = CARDSetAttributesAsync(channel, cards->channels[channel].fileNo, flags, done);
    cards->channels[channel].result = result;
    return !result;
}

bool SetMemoryCardFileStatusAsync(Manager* cards, s32 channel, Status status, Callback done) {
    s32 result = CARDSetStatusAsync(channel, cards->channels[channel].fileNo, &status, done);
    cards->channels[channel].result = result;
    return !result;
}

bool HasMemoryCardFileBanner(Manager* cards, s32 channel) {
    Status status;
    cards->channels[channel].result =
        CARDGetStatus(channel, cards->channels[channel].fileNo, &status);
#ifndef __MWERKS__
    // CARDGetStatus can return an error without writing the output structure.
    if (cards->channels[channel].result < 0) {
        return false;
    }
#endif
    return u8(status.offsetBanner != 0xFFFFFFFF);
}

bool IsMemoryCardSpaceInsufficient(const Manager* cards, s32 channel, s32 required) {
    s32 sector = cards->channels[channel].sectorSize;
    return sector * (cards->channels[channel].freeBytes / sector) < required;
}

bool PollMemoryCardOperation(Manager* cards, s32 channel) {
    cards->channels[channel].result = CARDGetResultCode(channel);
    return u8(cards->channels[channel].result != Busy);
}

bool UnmountMemoryCard(Manager* cards, s32 channel) {
    CloseMemoryCardFile(cards, channel);
    s32 result = CARDUnmount(channel);
    cards->channels[channel].result = result;
    if (result != Ready && result != NoCard) {
        return false;
    }
    return true;
}
}
} // namespace MemoryCards
