#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>

#include "charPipeline/GQRSetup.h"
#include "charPipeline/SKNControl.h"
#include "charPipeline/SKNMath.h"
#include "dolphin/os/OSCache.h"

static_assert(sizeof(SKNFile) == (sizeof(void*) == 4 ? 36 : 64), "skin header");
static_assert(sizeof(SKN1List) == (sizeof(void*) == 4 ? 64 : 72), "one bone");
static_assert(sizeof(SKN2List) == (sizeof(void*) == 4 ? 116 : 128), "two bones");
static_assert(sizeof(SKNAccList) == (sizeof(void*) == 4 ? 68 : 88), "accumulated");

// Locked-cache transfers complete immediately in the host tests.
alignas(32) static char cache[16384];
static int scale;
static unsigned flushes;

void SKNInit() {
    for (int i = 0; i < 4; ++i) SKBuffers[i] = cache + i * 4096;
    for (int i = 0; i < 2; ++i) {
        char* base = SKBuffers[2 * i];
        SKAccBuffers[i].source = reinterpret_cast<s16*>(base);
        SKAccBuffers[i].indices = reinterpret_cast<u16*>(base + 4096);
        SKAccBuffers[i].weights = reinterpret_cast<u8*>(base + 6144);
    }
}

void GQRSetup7(u32 load, u32 type, u32 store, u32 format) {
    assert(load == store && type == 7 && format == 7 && load <= 14);
    scale = 1 << load;
}

void SKNBzero32B(void* p, u32 bytes) {
    auto addr = reinterpret_cast<std::uintptr_t>(p);
    std::memset(static_cast<char*>(p) - (addr & 31), 0, bytes & ~31u);
}

void LCLoadBlocks(void* dst, void* src, u32 blocks) {
    assert(blocks && blocks <= 128);
    std::memcpy(dst, src, blocks * 32);
}

void LCStoreBlocks(void* dst, void* src, u32 blocks) {
    LCLoadBlocks(dst, src, blocks);
}

u32 LCLoadData(void* dst, void* src, u32 bytes) {
    assert(bytes > 0 && bytes <= 8192);
    std::memcpy(dst, src, (bytes + 31) & ~31u);
    return (bytes + 4095) >> 12;
}

u32 LCStoreData(void* dst, void* src, u32 bytes) {
    return LCLoadData(dst, src, bytes);
}

void LCQueueWait(u32 length) { assert(length <= 3); }
void DCStoreRange(void*, u32) {}
extern "C" void SKNFlushByIndex(const u16* indices, u32 count, void* base) {
    assert(indices && base && count);
    flushes += count;
}

void PSMTXReorder(const Mtx src, ROMtx dest) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) dest[j][i] = src[i][j];
    }
}

// Scalar equivalents of the paired-single kernels. Each record has an XYZ
// position and a normal. Only the position receives the matrix translation.
static void apply(const ROMtx m, const s16* src, float weight, float out[6]) {
    for (int i = 0; i < 6; ++i) {
        float value = i < 3 ? m[3][i] * scale : 0;
        for (int j = 0; j < 3; ++j) value += m[j][i % 3] * src[i / 3 * 3 + j];
        out[i] += value * weight;
    }
}

static void store(s16* dst, float values[6]) {
    for (int i = 0; i < 6; ++i) dst[i] = std::max(-32768.0f, std::min(32767.0f, values[i]));
}

void SKN1Vecs16Norms16(ROMtx m, const s16* src, s16* dst, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        float out[6] = {};
        apply(m, src + 6*i, 1, out);
        store(dst + 6*i, out);
    }
}

void SKN2Vecs16Norms16NoTouch(ROMtx a, ROMtx b, const u8* weights, const s16* src, s16* dst, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        float out[6] = {};
        apply(a, src + 6*i, weights[2*i] / 256.0f, out);
        apply(b, src + 6*i, weights[2*i+1] / 256.0f, out);
        store(dst + 6*i, out);
    }
}

void SKNAccVecs16Norms16Iu16(ROMtx m, u32 count, const s16* src, s16* dst, const u16* indices, const u8* weights) {
    for (u32 i = 0; i < count; ++i) {
        float out[6];
        s16* vertex = dst + 6*indices[i];
        std::copy(vertex, vertex + 6, out);
        apply(m, src + 6*i, weights[i] / 256.0f, out);
        store(vertex, out);
    }
}

void checkSkinPose(SKNFile* skin, Ptr output) {
    Mtx matrices[78];
    for (int i = 0; i < 78; ++i) {
        PSMTXIdentity(matrices[i]);
        matrices[i][0][0] = matrices[i][1][1] = 0;
        matrices[i][0][1] = -1;
        matrices[i][1][0] = 1;
        matrices[i][0][3] = 8.0f * i / (1 << skin->quantization);
    }
    flushes = 0;
    SKNIt(matrices, skin, output);
    assert(flushes == skin->flushCount);
}
