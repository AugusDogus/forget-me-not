#include "data/formats.h"
#include "data/layout.h"

#include <cmath>
#include <limits>
#include <unordered_map>

namespace awl::data {
namespace {

// GX samples the original tiled bytes. Include even the sub-tile mip levels
// in the bounds check, since each one still occupies at least one whole tile.
std::size_t imageSize(const TextureHeader& image) {
    if (!image.width || !image.height || image.unpacked || !std::isfinite(image.lodBias) ||
        image.maxLod > 10 || image.minLod > image.maxLod) {
        throw std::runtime_error("Invalid TPL image dimensions or mipmap levels");
    }
    unsigned width = 4, height = 4, bytes = 32;
    switch (image.format) {
    case GX_TF_I4:
    case GX_TF_CMPR: width = height = 8; break;
    case GX_TF_I8:
    case GX_TF_C8: width = 8; break;
    case GX_TF_RGB565:
    case GX_TF_RGB5A3: break;
    case GX_TF_RGBA8: bytes = 64; break;
    default: throw std::runtime_error("Unsupported TPL format " + std::to_string(image.format));
    }
    std::size_t result = 0;
    for (unsigned level = 0; level <= image.maxLod; ++level) {
        const auto w = std::max(1, image.width >> level);
        const auto h = std::max(1, image.height >> level);
        result += std::size_t(bytes) * ((w + width - 1) / width) * ((h + height - 1) / height);
    }
    return result;
}

template<class T>
T* offset(std::size_t position) {
    return reinterpret_cast<T*>(position);
}

struct Palette {
    Bytes source;
    Buffer image;
    std::unordered_map<std::size_t, std::size_t> images, cluts;
    std::size_t payload;

    template<class T>
    T* header(T* pointer, std::unordered_map<std::size_t, std::size_t>& addresses) {
        const auto from = reinterpret_cast<std::size_t>(pointer);
        const auto [pos, fresh] = addresses.try_emplace(from, image.size());
        if (fresh) {
            auto entry = record<T>(source, from);
            const auto data = reinterpret_cast<std::size_t>(entry.data);
            if (!data || data % 32) throw std::runtime_error("Invalid TPL data offset");
            if constexpr (std::is_same_v<T, TextureHeader>) {
                slice(source, data, imageSize(entry));
            } else {
                if (!entry.entries || entry.unpacked) throw std::runtime_error("Invalid TPL color table");
                slice(source, data, std::size_t(entry.entries) * 2);
            }
            entry.data = offset<void>(payload + data);
            image.resize(pos->second + sizeof(T));
            write(image, pos->second, entry);
        }
        return offset<T>(pos->second);
    }
};

} // namespace

Buffer convertTpl(Bytes data) {
    auto header = record<TexturePalette>(data);
    if (!header.count || header.count > std::numeric_limits<u16>::max()) {
        throw std::runtime_error("Invalid TPL entry count " + std::to_string(header.count));
    }
    const auto table = slice(data, reinterpret_cast<std::size_t>(header.entries),
                             header.count * Layout<TextureEntry>::size);
    // The image and CLUT headers can be shared. Reserve the maximum metadata
    // size before placing the unchanged backing bytes on a 32-byte boundary.
    const auto first = sizeof(TexturePalette) + header.count * sizeof(TextureEntry);
    const auto end = first + header.count * (sizeof(TextureHeader) + sizeof(TextureClut));
    Palette palette{data, Buffer(first), {}, {}, (end + 31) & ~std::size_t(31)};
    header.entries = offset<TextureEntry>(sizeof(TexturePalette));
    write(palette.image, 0, header);
    for (std::size_t i = 0; i < header.count; ++i) {
        auto entry = record<TextureEntry>(table, i * Layout<TextureEntry>::size);
        if (!entry.image) throw std::runtime_error("Missing TPL image " + std::to_string(i));
        entry.image = palette.header(entry.image, palette.images);
        if (entry.clut) entry.clut = palette.header(entry.clut, palette.cluts);
        write(palette.image, sizeof(TexturePalette) + i * sizeof(TextureEntry), entry);
    }
    palette.image.resize(palette.payload);
    palette.image.insert(palette.image.end(), data.begin(), data.end());
    return std::move(palette.image);
}

} // namespace awl::data
