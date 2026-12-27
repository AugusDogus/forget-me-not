#include "sdk/dvd_error.h"

#include "data/formats.h"
#include "game/Texture.h"
#include "sdk/dvd.h"

#include <cstring>
#include <stdexcept>
#include <vector>

namespace awl::dvd {
namespace {

// The five I4 images follow dvdErrorPalette in the main executable's
// read-only data. They are not files in the disc directory.
Bytes paletteBytes(Bytes disc) {
    constexpr std::size_t start = 0x80256c00;
    constexpr std::size_t length = 0x8026aa40 - start;
    const std::size_t offset = be32(disc, 0x420);
    const auto header = slice(disc, offset, 0x100);
    // DOL has seven text and eleven data sections, with parallel tables
    // of file offsets, memory addresses and lengths.
    for (unsigned i = 7; i < 18; ++i) {
        const auto base = be32(header, 0x48 + 4 * i);
        const auto size = be32(header, 0x90 + 4 * i);
        if (start >= base && start - base + length <= size) {
            const auto data = slice(disc, offset + be32(header, 4 * i), size);
            return slice(data, start - base, length);
        }
    }
    throw std::runtime_error("Missing DVD error textures in the GYWEE9 executable. Check the ISO.");
}

} // namespace

TexturePalette* errorPalette() {
    const auto source = paletteBytes(bytes());
    if (be32(source, 0) != 0x20af30 || be32(source, 4) != 5) {
        throw std::runtime_error("Expected five DVD error textures in GYWEE9. Check the ISO.");
    }
    const auto image = data::convertTpl(source);
    // Like the DOL, this storage outlives the game heap and stays GX-aligned.
    struct alignas(32) Line { u8 data[32]; };
    static std::vector<Line> storage;
    storage.resize((image.size() + sizeof(Line) - 1) / sizeof(Line));
    auto* palette = static_cast<TexturePalette*>(std::memcpy(storage.data(), image.data(), image.size()));
    return palette->Unpack();
}

} // namespace awl::dvd
