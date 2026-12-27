#include "charPipeline/GQRSetup.h"
#include "charPipeline/SKNControl.h"
#include "charPipeline/SKNMath.h"
#include "dolphin/os/OSCache.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace {
// SKNControl.c alternates two 8 KiB locked-cache banks. CPU copies finish
// synchronously, so queue waits and indexed writebacks require no work.
alignas(32) char cache[16384];
f32 vertexScale;

using Vertex = std::array<f32, 6>;

// Work in quantized units. Only positions receive the matrix translation.
Vertex transform(const ROMtx m, const s16* v) {
    Vertex result;
    for (int i = 0; i < 3; ++i) {
        const f32 x = std::fma(m[0][i], f32(v[0]), m[3][i] * vertexScale);
        const f32 xy = std::fma(m[1][i], f32(v[1]), x);
        const f32 normal = std::fma(m[1][i], f32(v[4]), m[0][i] * v[3]);
        result[i] = std::fma(m[2][i], f32(v[2]), xy);
        result[i + 3] = std::fma(m[2][i], f32(v[5]), normal);
    }
    return result;
}

s16 quantize(f32 value) {
    return static_cast<s16>(std::max(-32768.0f, std::min(32767.0f, value)));
}
} // namespace

void SKNInit() {
    for (int i = 0; i < 4; ++i) SKBuffers[i] = cache + 4096 * i;
    for (int i = 0; i < 2; ++i) {
        char* base = SKBuffers[2 * i];
        SKAccBuffers[i].source = reinterpret_cast<s16*>(base);
        SKAccBuffers[i].indices = reinterpret_cast<u16*>(base + 4096);
        SKAccBuffers[i].weights = reinterpret_cast<u8*>(base + 6144);
    }
}

void GQRSetup7(u32 load, u32 type, u32 store, u32 format) {
    assert(load == store && type == 7 && format == 7 && load <= 14);
    vertexScale = std::ldexp(1.0f, static_cast<int>(load));
}

void SKNBzero32B(void* dst, u32 bytes) {
    const auto prefix = reinterpret_cast<std::uintptr_t>(dst) & 31;
    std::memset(static_cast<char*>(dst) - prefix, 0, bytes & ~31u);
}

void LCLoadBlocks(void* dst, void* src, u32 blocks) {
    assert(blocks > 0 && blocks <= 128);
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

void LCQueueWait(u32) {}
extern "C" void SKNFlushByIndex(const u16*, u32, void*) {}

void SKN1Vecs16Norms16(ROMtx m, const s16* src, s16* dst, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        const auto vertex = transform(m, src + 6 * i);
        std::transform(vertex.begin(), vertex.end(), dst + 6 * i, quantize);
    }
}

void SKN2Vecs16Norms16NoTouch(ROMtx a, ROMtx b, const u8* weights,
                             const s16* src, s16* dst, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        const auto left = transform(a, src + 6 * i);
        const auto right = transform(b, src + 6 * i);
        const f32 wa = weights[2 * i] / 256.0f;
        const f32 wb = weights[2 * i + 1] / 256.0f;
        for (unsigned j = 0; j < left.size(); ++j) {
            dst[6 * i + j] = quantize(std::fma(right[j], wb, left[j] * wa));
        }
    }
}

void SKNAccVecs16Norms16Iu16(ROMtx m, u32 count, const s16* src, s16* dst,
                             const u16* indices, const u8* weights) {
    for (u32 i = 0; i < count; ++i) {
        const auto vertex = transform(m, src + 6 * i);
        s16* out = dst + 6 * indices[i];
        const f32 weight = weights[i] / 256.0f;
        for (unsigned j = 0; j < vertex.size(); ++j) {
            out[j] = quantize(std::fma(vertex[j], weight, f32(out[j])));
        }
    }
}
