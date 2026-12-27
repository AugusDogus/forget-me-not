#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FishRecord.h"

#ifdef AWL_HOST
#include "game/Preload.h"

PreloadTexture::PreloadTexture() : region(), texture(), even(0), odd(0) {}
PreloadGroup::PreloadGroup() : textures(NULL) {}
#else
struct PreloadTexture;
struct PreloadGroup;
#endif
struct MemoryArena;
struct LowBlock;
struct HighBlock;
struct RingBuffer;

struct RotationKey {
    Quaternion rotation;
    f32 time;
};

template <class Key> struct KeyTrack;

extern "C" {
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
void ReleaseMemoryArenaBlock(MemoryArena*, void* block);
bool IsAddressInArenaBlock(MemoryArena*, void* block, u8* point);
bool IsMemoryArenaFragmented(MemoryArena*);
void DestroyHighArenaBlock(void*, s32);
void DestroyLowArenaBlock(void*, s32);
void SlerpQuaternions(const Quaternion*, const Quaternion*, Quaternion*, f32);
extern const u32 lbl_80297218[]; // RingBuffer vtable
extern const u32 lbl_802C991C[]; // PreloadGroup vtable
extern const u32 lbl_802C9928[]; // PreloadTexture vtable
extern LowBlock lbl_802FC8C4[];
extern MemoryArena lowMemoryArena;
extern HighBlock lbl_802FD4FC[];
extern MemoryArena highMemoryArena;
extern bool lbl_80349488; // arenasFragmented
extern bool lbl_80349489; // lowArenaFragmented
extern bool lbl_8034948A; // highArenaFragmented
extern u32 lowArenaAllocationCount;
extern u32 highArenaAllocationCount;

static s16 speciesWeights[8][4] = {
    {50, 0, 0, 0},
    {45, 0, 0, 0},
    {5, 0, 10, 0},
    {0, 50, 0, 50},
    {0, 0, 5, 5},
    {0, 15, 0, 15},
    {0, 5, 0, 0},
    {0, 30, 85, 30},
};

static FishRecord fishRecords[16] = {
    {0x46F, 0, 1.0f, 1.8f, 150, 1500, 2, 5, 45, 1},
    {0x470, 0, 1.2f, 1.0f, 150, 1000, 2, 5, 45, 2},
    {0x471, 1, 1.5f, 1.8f, 200, 2500, 2, 8, 40, 1},
    {0x472, 1, 1.3f, 1.0f, 150, 1000, 2, 5, 40, 3},
    {0x473, 2, 3.5f, 1.8f, 1000, 5000, 5, 10, 40, 1},
    {0x474, 2, 3.0f, 1.0f, 1000, 3000, 5, 10, 45, 5},
    {0x475, 3, 1.2f, 1.8f, 150, 1500, 2, 5, 60, 1},
    {0x476, 3, 1.0f, 1.0f, 150, 1000, 2, 5, 60, 2},
    {0x477, 4, 3.5f, 1.8f, 1500, 5000, 2, 3, 40, 1},
    {0x478, 4, 2.8f, 1.0f, 1000, 3000, 2, 3, 45, 5},
    {0x479, 5, 2.3f, 1.8f, 500, 3000, 5, 10, 50, 1},
    {0x47A, 5, 1.8f, 1.0f, 300, 2500, 3, 8, 50, 4},
    {0x47B, 6, 3.0f, 1.8f, 500, 3000, 5, 10, 45, 1},
    {0x47C, 6, 2.5f, 1.0f, 300, 2500, 3, 8, 45, 4},
    {0x47D, 7, 2.0f, 1.8f, 250, 2500, 2, 8, 50, 1},
    {0x47E, 7, 1.5f, 1.0f, 200, 1000, 2, 5, 50, 3},
};

const s16* GetFishSpeciesWeights(s32 species) {
    return speciesWeights[species];
}

const FishRecord* GetFishRecord(s32 fishIndex) {
    return &fishRecords[fishIndex];
}

#ifndef AWL_HOST
PreloadTexture* ConstructPreloadTexture(PreloadTexture* texture) {
    Field<const u32*>(texture, 0) = lbl_802C9928;
    return texture;
}

PreloadGroup* ConstructPreloadGroup(PreloadGroup* group) {
    Field<const u32*>(group, 0) = lbl_802C991C;
    Field<PreloadTexture*>(group, 4) = NULL;
    return group;
}
#endif

void FreeLowArenaBlock(void* block) {
#ifndef AWL_HOST
    if (block != NULL) {
        --lowArenaAllocationCount;
    }
#endif
    ReleaseMemoryArenaBlock(&lowMemoryArena, block);
}

bool IsAddressInLowArenaBlock(void* block, u8* point) {
    return IsAddressInArenaBlock(&lowMemoryArena, block, point);
}

void FreeHighArenaBlock(void* block) {
#ifndef AWL_HOST
    if (block != NULL) {
        --highArenaAllocationCount;
    }
#endif
    ReleaseMemoryArenaBlock(&highMemoryArena, block);
}

bool CheckArenaFragmentation() {
    bool fragmented = false;
    lbl_80349488 = false;
    lbl_80349489 = false;
    if (IsMemoryArenaFragmented(&lowMemoryArena)) {
        fragmented = true;
        lbl_80349489 = true;
        lbl_80349488 = true;
    }
    lbl_8034948A = false;
    if (IsMemoryArenaFragmented(&highMemoryArena)) {
        fragmented = true;
        lbl_8034948A = true;
        lbl_80349488 = true;
    }
    return fragmented;
}

void FreeArrayBlock(void* block) {
    FreeLowArenaBlock(block);
}

#ifndef AWL_HOST
// Host array destructors are registered by the compiler with the native stride.
void DestroyHighArenaBlockArray() {
    __destroy_arr(lbl_802FD4FC, &DestroyHighArenaBlock, 0x18, 0x1000);
}

void DestroyLowArenaBlockArray() {
    __destroy_arr(lbl_802FC8C4, &DestroyLowArenaBlock, 0x18, 0x80);
}
#endif

#ifndef AWL_HOST
RingBuffer* ConstructRingBuffer(RingBuffer* buffer) {
    Field<const u32*>(buffer, 0x20) = lbl_80297218;
    Field<u8**>(buffer, 0) = NULL;
    Field<u32>(buffer, 4) = 0;
    Field<u32>(buffer, 8) = 0;
    Field<u8*>(buffer, 0xC) = NULL;
    Field<bool>(buffer, 0x10) = false;
    Field<bool>(buffer, 0x11) = false;
    Field<u16>(buffer, 0x12) = 0;
    Field<u16>(buffer, 0x14) = 0;
    return buffer;
}
#endif

void InterpolateRotationKeys(KeyTrack<RotationKey>*, Quaternion* rotation, const RotationKey* left,
                             const RotationKey* right, f32 time) {
    f32 t = left->time == right->time ? 0.0f : (time - left->time) / (right->time - left->time);
    SlerpQuaternions(&left->rotation, &right->rotation, rotation, t);
}
}
