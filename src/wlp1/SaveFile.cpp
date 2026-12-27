#include "game/FrameEvents.h"
#include "wlp1/SaveSlot.h"

extern "C" {
extern const u8 savedSlotFlag;

s32 UpdateSaveFileSlot(SaveDataManager* self, s32 slot) {
    s32 savedSlot = GetSaveSlotEntryIndex(self, slot);
    s32 index = GetSaveSlotIndex(self, slot);
    self->header.slots[savedSlot] = slot;
    self->header.slots[index] |= savedSlotFlag;
    self->header.usedSlots |= 1U << index;
    self->header.sequence = NextSaveSequence(self, self->header.sequence);
    SerializeSaveSlot(self, slot);
    WriteSaveFileHeader(self);
    BuildSaveCardArtwork(self, gClock->Chapter());
    ComputeSaveFileChecksum(self);
    StoreSaveFileChecksum(self);
    return 1;
}

extern u32 lbl_2_bss_450[];

void InitializeSaveCrcTable(SaveDataManager*) {
    for (u32 i = 0; i < 256; ++i) {
        u32 crc = i << 24;
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 0x80000000) {
                crc = (crc << 1) ^ 0x04C11DB7;
            } else {
                crc <<= 1;
            }
        }
        lbl_2_bss_450[i] = crc;
    }
}

u32 ComputeSaveCrc32(const SaveDataManager*, const u8* data, s32 size) {
    u32 crc = 0xFFFFFFFF;
    while (--size >= 0) {
        crc = (crc << 8) ^ lbl_2_bss_450[((crc >> 24) ^ *data++) & 0xFF];
    }
    return ~crc;
}
}
