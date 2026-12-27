// Built inside the pinned Aurora target, with its GX command definitions.
#include "gx_between_renderer.h"

#include "gx/fifo.hpp"
#include "gx/gx.hpp"
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXCommandList.h>

#include <cstring>
#include <span>
#include <utility>

namespace awl::gx::between {
namespace {
namespace fifo = aurora::gx::fifo;

// The game marks the *end* of each GX_PNMTX0 load. Validate the XF header
// before patching to avoid interpreting arbitrary display-list bytes.
bool matrix(std::span<u8> bytes, unsigned end, const float source[3][4], bool normal) {
    const unsigned columns = normal ? 3 : 4;
    const unsigned size = 5 + 3 * columns * sizeof(float);
    if (end < size || end > bytes.size()) return false;
    auto* command = bytes.data() + end - size;
    if (command[0] != GX_LOAD_XF_REG || read_bits<u32>(command + 1) != (normal ? 0x00080400u : 0x000b0000u))
        return false;
    auto* dest = command + 5;
    for (int row = 0; row < 3; ++row) {
        for (unsigned column = 0; column < columns; ++column) {
            const auto value = bswap(source[row][column]);
            std::memcpy(dest, &value, sizeof(value));
            dest += sizeof(value);
        }
    }
    return true;
}

bool arrays(std::span<u8> bytes, const SkinPatch& skin) {
    // Each GXSetArray emits Aurora's 64-bit array base, size and endian flag,
    // then a CP stride. The second array begins six bytes into the first.
    constexpr unsigned length = 22;
    if (skin.arrays < 2 * length || skin.arrays > bytes.size()) return false;
    for (unsigned i = 0; i < 2; ++i) {
        auto* command = bytes.data() + skin.arrays - (2 - i) * length;
        const auto skip = i * 6;
        if (command[0] != GX_AURORA || read_bits<u16>(command + 1) != (GX_AURORA_LOAD_ARRAYBASE | i) ||
            read_bits<u64>(command + 3) != reinterpret_cast<uintptr_t>(skin.source) + skip ||
            read_bits<u32>(command + 11) != skin.vertices.size() * sizeof(Vertex) - skip ||
            command[16] != GX_LOAD_CP_REG || command[17] != (GX_CP_REG_ARRAYSTRIDE | i) ||
            read_bits<u32>(command + 18) != sizeof(Vertex)) return false;
        const auto pointer = bswap(reinterpret_cast<uintptr_t>(skin.vertices.data()) + skip);
        std::memcpy(command + 3, &pointer, sizeof(pointer));
    }
    return true;
}

bool apply(std::span<u8> bytes, const Patches& patches) {
    for (const auto& patch : patches.matrices) {
        if (!matrix(bytes, patch.position, patch.matrix, false)) return false;
        if (patch.normal && !matrix(bytes, patch.normal, patch.matrix, true)) return false;
    }
    for (const auto& patch : patches.skins) {
        if (!arrays(bytes, patch)) return false;
    }
    for (const auto& patch : patches.waves) {
        // A 2x4 texture matrix translates the sampled UVs in its last column.
        constexpr unsigned size = 5 + 8 * sizeof(float);
        if (patch.end < size || patch.end > bytes.size()) return false;
        auto* command = bytes.data() + patch.end - size;
        if (command[0] != GX_LOAD_XF_REG || read_bits<u32>(command + 1) != (0x70000u | patch.slot * 4))
            return false;
        const auto u = bswap(patch.u), v = bswap(patch.v);
        std::memcpy(command + 5 + 3 * sizeof(float), &u, sizeof(u));
        std::memcpy(command + 5 + 7 * sizeof(float), &v, sizeof(v));
    }
    return true;
}
} // namespace

bool record() {
    if (fifo::processing_mode() != fifo::ProcessingMode::Inline) return false;
    // The GPU frame is already open. Suspend only the FIFO's per-draw publish.
    fifo::drain();
    fifo::end_frame();
    return true;
}

unsigned offset() { return fifo::get_buffer_size(); }

void submit(const Patches& patches, const char* capture) {
    fifo::begin_frame();
    if ((patches.matrices.empty() && patches.skins.empty() && patches.waves.empty()) || !canDrawMidpoint())
        return fifo::publish();

    // No frame data escapes the draw queue. In particular the original skin
    // pointers can be reused by the next game update before its GXCopyDisp.
    std::span commands(fifo::detail::sBufferData, fifo::get_buffer_size());
    std::vector<u8> original(commands.begin(), commands.end());
    if (apply(commands, patches)) {
        auto before = aurora::gx::g_gxState;
        fifo::drain();
        // Start the original from the same inherited registers and EFB clear
        // values. The private display copy never changes the game's GX cache.
        aurora::gx::g_gxState = std::move(before);
        aurora::gx::g_gxState.dirty = aurora::gx::DirtyAll;
        presentMidpoint(capture);
    } else {
        fifo::clear_buffer();
    }
    fifo::write_data(original.data(), original.size());
    fifo::publish();
}
} // namespace awl::gx::between
