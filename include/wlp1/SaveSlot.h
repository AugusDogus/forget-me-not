#ifndef WLP1_SAVE_SLOT_H
#define WLP1_SAVE_SLOT_H

#include "game/SaveDataManager.h"

namespace SaveSlot {
enum { BlockSize = 0x2000, FileSize = 0x5E000 };

typedef u8 Name[15];

struct Header {
    u32 checksum;
    u32 sequence;
    Name names[2]; // player, farm
    u32 ticks;
};

inline s32 TransferSize(const SaveDataManager* file) {
    return file->size / BlockSize * BlockSize + BlockSize;
}

inline s32 Offset(const SaveDataManager* file, s32 index) {
    // The first two blocks hold card artwork and the file header. Even an
    // exact block multiple advances to the next boundary for the slot stride.
    s32 stride = (file->size + BlockSize) / BlockSize * BlockSize;
    return index * stride + 2 * BlockSize;
}
} // namespace SaveSlot

extern "C" {
s32 GetSaveHeaderBlockOffset();
u8* GetSaveHeaderBlock(const SaveDataManager*);
s32 GetSaveHeaderWriteOffset(const SaveDataManager*);
u8* GetSaveHeaderWriteBuffer(const SaveDataManager*);
s32 GetSaveSlotIndex(const SaveDataManager*, s32 slot);
s32 GetSaveSlotEntryIndex(const SaveDataManager*, s32 slot);
s32 ComputeSaveSlotOffset(const SaveDataManager*, s32 index);
u8* GetSaveSlotBuffer(const SaveDataManager*, s32 index);
s32 GetSaveSlotWriteOffset(const SaveDataManager*, s32 slot);
u8* GetSaveSlotWriteBuffer(const SaveDataManager*, s32 slot);

s32 InitializeEmptySaveFile(SaveDataManager*);
s32 ReadSaveFileHeader(SaveDataManager*);
s32 BeforeCardFileResetPrompt(SaveDataManager*);
s32 WriteSaveFileHeader(SaveDataManager*);
s32 BuildSaveCardArtwork(SaveDataManager*, u32 chapter);
s32 MeasureSaveSlotSize(SaveDataManager*);
void TransferGameSaveSections(SaveDataManager*, SaveStream::Mode);
bool AreSaveSlotsEmpty(SaveDataManager*);
bool IsSaveSlotOccupied(const SaveDataManager*, s32 slot);
s32 CopySaveSlotHeader(const SaveDataManager*, SaveSlot::Header*, s32 slot);
void RestoreSaveSlotClock(const SaveDataManager*, s32 slot);
s32 LoadSaveSlotData(SaveDataManager*, s32 slot);
s32 UpdateSaveFileSlot(SaveDataManager*, s32 slot);
s32 SerializeSaveSlot(SaveDataManager*, s32 slot);
u32 NextSaveSequence(const SaveDataManager*, u32 sequence);

void InitializeSaveCrcTable(SaveDataManager*);
u32 ComputeSaveCrc32(const SaveDataManager*, const u8* data, s32 size);
u32 ComputeSaveFileChecksum(SaveDataManager*);
void ReadSaveFileChecksum(SaveDataManager*);
void StoreSaveFileChecksum(SaveDataManager*);
u8 VerifySaveFileChecksum(SaveDataManager*);
}

#endif
