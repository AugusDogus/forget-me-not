#pragma once

#include "game/MemoryCards.h"

#include <filesystem>

namespace awl::card {
inline constexpr char imageFilename[] = "GYWEE9.awlcard";

// The launcher opts in to a private slot A. The game still mounts it via CARDMountAsync.
void mount(const std::filesystem::path& directory);
void pump();
} // namespace awl::card

extern "C" {
void CARDInit();
s32 CARDProbeEx(s32 channel, s32* megabits, s32* sectorSize);
s32 CARDMountAsync(s32 channel, void* workArea, MemoryCards::Callback detach, MemoryCards::Callback done);
s32 CARDUnmount(s32 channel);
s32 CARDCheckAsync(s32 channel, MemoryCards::Callback done);
s32 CARDFormatAsync(s32 channel, MemoryCards::Callback done);
s32 CARDFreeBlocks(s32 channel, s32* freeBytes, s32* freeFiles);
s32 CARDGetResultCode(s32 channel);
s32 CARDGetXferredBytes(s32 channel);
s32 GetCardTransferByteCount(s32 channel);
s32 CARDOpen(s32 channel, const char* name, MemoryCards::FileInfo* file);
s32 CARDClose(MemoryCards::FileInfo* file);
s32 CARDCreateAsync(s32 channel, const char* name, u32 size, MemoryCards::FileInfo* file,
                    MemoryCards::Callback done);
s32 CARDReadAsync(MemoryCards::FileInfo* file, void* buffer, s32 length, s32 offset, MemoryCards::Callback done);
s32 CARDWriteAsync(MemoryCards::FileInfo* file, const void* buffer, s32 length, s32 offset,
                   MemoryCards::Callback done);
s32 CARDGetStatus(s32 channel, s32 fileNo, MemoryCards::Status* status);
s32 CARDSetStatusAsync(s32 channel, s32 fileNo, MemoryCards::Status* status, MemoryCards::Callback done);
s32 CARDSetAttributesAsync(s32 channel, s32 fileNo, u8 attributes, MemoryCards::Callback done);
}
